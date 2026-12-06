#include "client/client.hpp"
#include "engine/core/config.hpp"
#include <random>
#include <stdexcept>

namespace vimp {
namespace p = protocol;
Client::Client(NetworkRuntime &network, std::shared_ptr<spdlog::logger> logger)
    : network_(network), logger_(std::move(logger)) {
    if (!logger_)
        throw std::invalid_argument("Client requires a logger");
}
Client::~Client() {
    if (connection_ != k_HSteamNetConnection_Invalid)
        network_.sockets().CloseConnection(connection_, 1000, "Client destroyed", false);
}
void Client::connect(const std::string &host, std::uint16_t port, std::string name) {
    if (state_ != ClientState::Idle)
        throw std::logic_error("Create a new client to reconnect");
    if (!is_ipv4(host) || !port)
        throw std::invalid_argument("Expected IPv4 and port 1..65535");
    std::random_device random;
    std::mt19937_64 generator(random());
    nonce_ = generator();
    if (!nonce_)
        nonce_ = 1;
    (void)p::encode(p::ClientHello{nonce_, name});
    name_ = std::move(name);
    SteamNetworkingIPAddr address{};
    if (!address.ParseString(host.c_str()))
        throw std::invalid_argument("Invalid server address");
    address.m_port = port;
    auto options = NetworkRuntime::connection_options();
    connection_ = network_.sockets().ConnectByIPAddress(address, static_cast<int>(options.size()),
                                                        options.data());
    if (connection_ == k_HSteamNetConnection_Invalid)
        throw std::runtime_error("Cannot create connection");
    started_ = lastActivity_ = lastPing_ = Clock::now();
    state_ = ClientState::Connecting;
    logger_->info("[CLIENT] Connecting to {}:{}", host, port);
}
void Client::finish(ClientState state, std::string reason) {
    if (connection_ != k_HSteamNetConnection_Invalid) {
        network_.sockets().CloseConnection(connection_, 1000, "Client closing", false);
        connection_ = k_HSteamNetConnection_Invalid;
    }
    state_ = state;
    if (state == ClientState::Failed) {
        error_ = std::move(reason);
        logger_->error("[CLIENT] {}", error_);
    } else
        logger_->info("[CLIENT] {}", reason);
}
bool Client::ping() {
    if (state_ != ClientState::Active)
        return false;
    const auto sequence = nextPing_++;
    if (!network_.send(connection_, p::Ping{session_, sequence})) {
        finish(ClientState::Failed, "Ping send failed");
        return false;
    }
    pendingPing_ = sequence;
    lastPing_ = Clock::now();
    return true;
}
void Client::disconnect() {
    if (state_ == ClientState::Closed || state_ == ClientState::Failed ||
        state_ == ClientState::Disconnecting)
        return;
    if (state_ != ClientState::Active) {
        finish(ClientState::Closed, "Disconnected before handshake");
        return;
    }
    if (!network_.send(connection_, p::ClientDisconnect{session_})) {
        finish(ClientState::Failed, "Disconnect send failed");
        return;
    }
    network_.sockets().FlushMessagesOnConnection(connection_);
    state_ = ClientState::Disconnecting;
    disconnectStarted_ = Clock::now();
}
void Client::handle(const SteamNetworkingMessage_t &message) {
    if (message.m_cbSize < 0) {
        finish(ClientState::Failed, "Negative packet size");
        return;
    }
    const auto packet = p::decode({static_cast<const std::uint8_t *>(message.m_pData),
                                   static_cast<std::size_t>(message.m_cbSize)});
    if (!packet ||
        (p::reliable(p::type(*packet)) && !(message.m_nFlags & k_nSteamNetworkingSend_Reliable))) {
        finish(ClientState::Failed, "Invalid server packet");
        return;
    }
    if (const auto *error = std::get_if<p::Error>(&*packet)) {
        finish(error->code == p::ErrorCode::ServerShutdown ? ClientState::Closed
                                                           : ClientState::Failed,
               error->message);
        return;
    }
    if (state_ == ClientState::Handshaking) {
        const auto *welcome = std::get_if<p::ServerWelcome>(&*packet);
        if (!welcome || welcome->nonce != nonce_) {
            finish(ClientState::Failed, "Invalid handshake response");
            return;
        }
        session_ = welcome->session;
        heartbeatMs_ = welcome->heartbeatMs;
        timeoutMs_ = welcome->timeoutMs;
        lastActivity_ = lastPing_ = Clock::now();
        state_ = ClientState::Active;
        logger_->info("[CLIENT] Handshake complete; session {}", session_);
        return;
    }
    if (state_ != ClientState::Active && state_ != ClientState::Disconnecting) {
        finish(ClientState::Failed, "Unexpected server message");
        return;
    }
    if (const auto *ping = std::get_if<p::Ping>(&*packet); ping && ping->session == session_) {
        if (!network_.send(connection_, p::Pong{session_, ping->sequence})) {
            finish(ClientState::Failed, "Pong send failed");
            return;
        }
        lastActivity_ = Clock::now();
    } else if (const auto *pong = std::get_if<p::Pong>(&*packet);
               pong && pong->session == session_) {
        if (pong->sequence == pendingPing_) {
            pendingPing_ = 0;
            ++pongs_;
            lastActivity_ = Clock::now();
            rttMs_ = std::chrono::duration<double, std::milli>(lastActivity_ - lastPing_).count();
            logger_->info("[CLIENT] RTT {:.2f} ms", *rttMs_);
        }
    } else
        finish(ClientState::Failed, "Unexpected message or wrong session");
}
void Client::poll() {
    if (connection_ == k_HSteamNetConnection_Invalid)
        return;
    network_.pump();
    SteamNetConnectionInfo_t info{};
    if (!network_.sockets().GetConnectionInfo(connection_, &info)) {
        finish(ClientState::Failed, "Connection handle disappeared");
        return;
    }
    if (state_ == ClientState::Connecting &&
        info.m_eState == k_ESteamNetworkingConnectionState_Connected) {
        if (!network_.send(connection_, p::ClientHello{nonce_, name_})) {
            finish(ClientState::Failed, "Hello send failed");
            return;
        }
        state_ = ClientState::Handshaking;
    }
    for (int i = 0; i < 128 && connection_ != k_HSteamNetConnection_Invalid; ++i) {
        SteamNetworkingMessage_t *raw = nullptr;
        const auto count = network_.sockets().ReceiveMessagesOnConnection(connection_, &raw, 1);
        if (count < 0) {
            finish(ClientState::Failed, "Receive failed");
            return;
        }
        if (!count)
            break;
        MessagePtr message(raw);
        handle(*message);
    }
    if (connection_ == k_HSteamNetConnection_Invalid)
        return;
    if (info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer ||
        info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) {
        const bool acknowledged = state_ == ClientState::Disconnecting &&
                                  info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer &&
                                  info.m_eEndReason == 1000;
        finish(acknowledged ? ClientState::Closed : ClientState::Failed,
               acknowledged ? "Disconnected cleanly"
                            : "Transport closed without disconnect acknowledgement");
        return;
    }
    const auto now = Clock::now();
    if ((state_ == ClientState::Connecting || state_ == ClientState::Handshaking) &&
        now - started_ >= std::chrono::seconds(6)) {
        finish(ClientState::Failed, "Connection or handshake timeout");
    } else if (state_ == ClientState::Active) {
        if (now - lastActivity_ >= std::chrono::milliseconds(timeoutMs_))
            finish(ClientState::Failed, "Server heartbeat timeout");
        else if (now - lastPing_ >= std::chrono::milliseconds(heartbeatMs_))
            ping();
    } else if (state_ == ClientState::Disconnecting &&
               now - disconnectStarted_ >= std::chrono::seconds(2)) {
        finish(ClientState::Failed, "Disconnect acknowledgement timeout");
    }
}
} // namespace vimp
