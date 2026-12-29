// ROCLIC
#include "client/client.hpp"
#include "engine/core/config.hpp"
#include "engine/synchronization/positions.hpp"
#include <algorithm>
#include <limits>
#include <random>
#include <stdexcept>
// ROCLIC

namespace vimp {
namespace p = protocol;
namespace {
std::string_view vehicle_status_message(p::VehicleActionStatus status) {
    using Status = p::VehicleActionStatus;
    switch (status) {
    case Status::Applied:
        return "applied";
    case Status::AlreadySeated:
        return "leave your current seat first";
    case Status::NotSeated:
        return "you are already on foot";
    case Status::Unavailable:
        return "no vehicle is available";
    case Status::TooFar:
        return "the vehicle is too far away";
    case Status::Occupied:
        return "the requested seats are occupied";
    }
    return "unknown result";
}

std::string transport_failure(const SteamNetConnectionInfo_t &info) {
    std::string detail(info.m_szEndDebug, std::ranges::find(info.m_szEndDebug, '\0'));
    std::ranges::replace_if(detail, [](unsigned char ch) { return ch < 32 || ch == 127; }, '?');
    auto reason = "Transport closed (reason " + std::to_string(info.m_eEndReason) + ")";
    if (!detail.empty())
        reason += " " + detail;
    return reason;
}
} // namespace

Client::Client(NetworkRuntime &network, std::shared_ptr<spdlog::logger> logger)
    : network_(network), logger_(std::move(logger)) {
    if (!logger_)
        throw std::invalid_argument("Client requires a logger");
}
Client::~Client() {
    if (connection_ != k_HSteamNetConnection_Invalid)
        network_.sockets().CloseConnection(connection_, 1000, "Client destroyed", false);
}
void Client::connect(const std::string &host, std::uint16_t port, std::string name,
                     ConnectOptions options) {
    if (state_ != ClientState::Idle && state_ != ClientState::Closed &&
        state_ != ClientState::Failed)
        throw std::logic_error("Client already has an active connection");
    if (!is_ipv4(host) || !port)
        throw std::invalid_argument("Expected IPv4 and port 1..65535");
    if (options.reconnectAttempts > 5)
        throw std::invalid_argument("Expected at most five reconnect attempts");
    if (!options.joinTicket.empty()) {
        options.requestedCapabilities |= p::join_ticket_capability;
        options.requiredCapabilities |= p::join_ticket_capability;
    }
    if (options.reconnectAttempts)
        options.requestedCapabilities |= p::resume_session_capability;
    host_ = host;
    port_ = port;
    name_ = std::move(name);
    reconnectRemaining_ = 0;
    reconnecting_ = false;
    resumeToken_.reset();
    resumeSession_ = 0;
    open_connection(std::move(options));
}

void Client::open_connection(ConnectOptions options) {
    std::random_device random;
    std::mt19937_64 generator(random());
    nonce_ = generator();
    if (!nonce_)
        nonce_ = 1;
    if (!reconnecting_ || !resumeToken_)
        (void)p::encode(p::ClientHello{nonce_, name_, options.requestedCapabilities,
                                       options.requiredCapabilities, options.joinTicket});
    SteamNetworkingIPAddr address{};
    if (!address.ParseString(host_.c_str()))
        throw std::invalid_argument("Invalid server address");
    address.m_port = port_;
    auto transportOptions = NetworkRuntime::connection_options();
    connection_ = network_.sockets().ConnectByIPAddress(
        address, static_cast<int>(transportOptions.size()), transportOptions.data());
    if (connection_ == k_HSteamNetConnection_Invalid)
        throw std::runtime_error("Cannot create connection");
    options_ = std::move(options);
    session_ = pongs_ = actionSequence_ = 0;
    capabilities_ = 0;
    heartbeatMs_ = 1000;
    timeoutMs_ = 10000;
    error_.clear();
    errorCode_.reset();
    transportEndReason_.reset();
    rttMs_.reset();
    snapshot_.reset();
    environment_.reset();
    talk_ = Talk::Off;
    if (!reconnecting_ || !resumeToken_) {
        mutedPeers_.clear();
        mixer_ = {};
        voiceSequence_ = 0;
    }
    streams_.clear();
    if (encoder_)
        encoder_->reset();
    extensions_.reset();
    weather_.reset();
    worldClock_.reset();
    receivedMessages_ = receivedBytes_ = 0;
    fragmentsReceived_ = compressedFragments_ = fragmentSavings_ = 0;
    worldAssembly_ = {};
    interpolation_.reset();
    catalog_.clear();
    playerEntity_.reset();
    prediction_.reset();
    vehicle_.reset();
    vehicleSeat_ = p::no_vehicle_seat;
    lastVehicleRequest_ = lastMoveSent_ = 0;
    transitionFence_.reset();
    pendingVehicleAction_.reset();
    vehicleActionResult_.reset();
    pings_.reset();
    clockOffset_ = {};
    started_ = lastActivity_ = lastPing_ = Clock::now();
    resourceInput_ = {p::resource_events_per_second, p::resource_event_bytes_per_second, started_};
    resourceOutput_ = resourceInput_;
    state_ = ClientState::Connecting;
    logger_->info("[CLIENT] Connecting to {}:{}", host_, port_);
}
void Client::finish(ClientState state, std::string reason, bool retryable) {
    talk_ = Talk::Off;
    if (connection_ != k_HSteamNetConnection_Invalid) {
        network_.sockets().CloseConnection(connection_, 1000, "Client closing", false);
        connection_ = k_HSteamNetConnection_Invalid;
    }
    if (retryable && (state_ == ClientState::Active || reconnecting_) &&
        state_ != ClientState::Disconnecting && reconnectRemaining_) {
        state_ = ClientState::WaitingToReconnect;
        nextReconnect_ = Clock::now() + std::chrono::milliseconds(500);
        logger_->warn("[CLIENT] {}; reconnect scheduled ({} attempts left)", reason,
                      reconnectRemaining_);
        return;
    }
    reconnecting_ = false;
    resumeToken_.reset();
    resumeSession_ = 0;
    state_ = state;
    if (state == ClientState::Failed) {
        error_ = std::move(reason);
        if (errorCode_)
            logger_->error("[CLIENT] {} (VIMP code {})", error_, static_cast<unsigned>(*errorCode_));
        else
            logger_->error("[CLIENT] {}", error_);
    } else
        logger_->info("[CLIENT] {}", reason);
}
bool Client::ping() {
    if (state_ != ClientState::Active)
        return false;
    lastPing_ = Clock::now();
    const auto sequence = pings_.issue(lastPing_);
    const auto result = network_.send_heartbeat(connection_, p::Ping{session_, sequence});
    if (result != HeartbeatSend::Queued)
        pings_.discard_last();
    if (result == HeartbeatSend::Failed) {
        finish(ClientState::Failed, "Ping send failed", true);
    }
    return result == HeartbeatSend::Queued;
}
bool Client::sample_movement(IClientAdapter &adapter) {
    if (state_ != ClientState::Active || pendingVehicleAction_ || !prediction_ ||
        !prediction_->ready_to_issue())
        return false;
    const auto direction = adapter.movement();
    return direction && move(*direction);
}

bool Client::present(IClientAdapter &adapter, Clock::time_point now) {
    if (state_ != ClientState::Active)
        return false;
    const auto world = render_buffered_world(now);
    if (!world || world->entities.size() > p::max_world_entities)
        return false;
    ClientFrame frame{world->sequence, world->entities, playerEntity_, vehicle_, vehicleSeat_,
                      world_millis(now), {}, {}};
    if (weather_)
        frame.weather = weather_->value;
    if (environment_)
        frame.environment = environment_->value;
    adapter.present(frame);
    return true;
}

bool Client::move(MoveDirection direction) {
    if (direction < MoveDirection::North || direction > MoveDirection::West)
        return false;
    if (state_ != ClientState::Active || pendingVehicleAction_ || !prediction_ ||
        !prediction_->ready_to_issue())
        return false;
    const auto sequence = prediction_->next_sequence();
    if (!network_.send(connection_, p::MoveInput{session_, sequence, direction})) {
        finish(ClientState::Failed, "Movement send failed");
        return false;
    }
    prediction_->record(direction);
    lastMoveSent_ = sequence;
    return true;
}
bool Client::request_vehicle(p::VehicleActionKind action, EntityId target) {
    if (state_ != ClientState::Active || !(capabilities_ & p::vehicle_seating_capability) ||
        !playerEntity_ || pendingVehicleAction_ || lastVehicleRequest_ == std::numeric_limits<std::uint64_t>::max())
        return false;
    if ((action != p::VehicleActionKind::EnterDriver && action != p::VehicleActionKind::EnterPassenger &&
         action != p::VehicleActionKind::Exit) || (action == p::VehicleActionKind::Exit && target))
        return false;
    const p::VehicleAction request{session_, lastVehicleRequest_ + 1, action, target};
    if (!network_.send(connection_, request)) {
        finish(ClientState::Failed, "Vehicle action send failed");
        return false;
    }
    lastVehicleRequest_ = request.request;
    pendingVehicleAction_.emplace(PendingVehicleAction{request, Clock::now()});
    vehicleActionResult_.reset();
    return true;
}

void Client::receive_vehicle_result(const p::VehicleActionResult &result) {
    if (!(capabilities_ & p::vehicle_seating_capability) || result.session != session_ ||
        !pendingVehicleAction_ || result.request != pendingVehicleAction_->action.request ||
        result.acknowledged > lastMoveSent_) {
        finish(ClientState::Failed, "Invalid vehicle action response");
        return;
    }
    const auto request = pendingVehicleAction_->action;
    pendingVehicleAction_.reset();
    if (state_ != ClientState::Active)
        return;
    if (result.status != p::VehicleActionStatus::Applied) {
        vehicleActionResult_ = result;
        logger_->info("[VEHICLE] Action declined: {}", vehicle_status_message(result.status));
        return;
    }
    const auto onFoot = result.seat == p::no_vehicle_seat;
    const auto driving = result.seat == p::driver_seat;
    if (result.acknowledged != lastMoveSent_ || (request.vehicle && request.vehicle != result.vehicle) ||
        onFoot != (request.action == p::VehicleActionKind::Exit) ||
        driving != (request.action == p::VehicleActionKind::EnterDriver)) {
        finish(ClientState::Failed, "Vehicle action response does not match the request");
        return;
    }
    vehicleActionResult_ = result;
    vehicleSeat_ = result.seat;
    playerEntity_ = result.entity;
    vehicle_ = onFoot ? std::nullopt : std::optional<EntityId>(result.vehicle);
    // Old unreliable player updates can arrive after the reliable seat transition.
    transitionFence_ = result.acknowledged;
    if (onFoot || driving)
        prediction_.emplace(result.position, driving ? MoveMode::Drive : MoveMode::Walk,
                            result.acknowledged);
    else
        prediction_.reset();
    if (onFoot)
        logger_->info("[VEHICLE] On foot");
    else
        logger_->info("[VEHICLE] {} entity {} seat {}", driving ? "Driver" : "Passenger",
                      result.vehicle, result.seat);
}
std::optional<std::uint32_t> Client::world_millis(Clock::time_point now) const {
    if (!worldClock_ || state_ != ClientState::Active)
        return std::nullopt;
    if (worldClock_->rate == 0)
        return worldClock_->dayMs;
    const auto estimate = clock_offset();
    if (!estimate)
        return std::nullopt;
    const auto local = clock_microseconds(now);
    const auto offset = estimate->offsetUs;
    if (offset < 0 && local < static_cast<std::uint64_t>(-offset))
        return std::nullopt;
    const auto remote = offset < 0 ? local - static_cast<std::uint64_t>(-offset)
                                   : local + static_cast<std::uint64_t>(offset);
    return p::world_millis_at(*worldClock_, remote);
}

bool Client::request_prop(EntityId target, bool open) {
    return state_ == ClientState::Active && (capabilities_ & p::interaction_capability) &&
           playerEntity_ && target && target != *playerEntity_ && !vehicle_ && !pendingVehicleAction_ &&
           network_.send(connection_, p::PropRequest{session_, target, open});
}

bool Client::request_action(p::ActionKind action) {
    return state_ == ClientState::Active && (capabilities_ & p::actor_action_capability) &&
           playerEntity_ && !vehicle_ && !pendingVehicleAction_ && p::valid_action(action) &&
           network_.send(connection_, p::ActionRequest{session_, action});
}

bool Client::send_resource_event(std::string_view resource, std::string_view topic,
                                 ResourceSetting value) {
    if (state_ != ClientState::Active || !(capabilities_ & p::resource_events_capability) ||
        !valid_resource_name(resource) || !valid_resource_name(topic) ||
        !valid_resource_event_value(value))
        return false;
    return resourceOutput_.allow(p::max_packet_size, Clock::now()) &&
           network_.send(connection_, p::ResourceEvent{session_, std::string(resource),
                                                       std::string(topic), std::move(value)});
}

std::optional<InterpolatedWorld> Client::render_world(Clock::time_point renderAt) const {
    constexpr auto maxIdleBlend =
        std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(150));
    const auto maxBlend =
        (capabilities_ & p::idle_world_capability) ? maxIdleBlend : Clock::duration::max();
    auto rendered = interpolation_.sample(renderAt, maxBlend);
    if (rendered) {
        for (auto &entity : rendered->entities) {
            const auto entry =
                std::ranges::lower_bound(catalog_, entity.id, {}, &p::CatalogEntity::id);
            if (entry != catalog_.end() && entry->id == entity.id) {
                entity.kind = entry->kind;
                entity.state = entry->state;
                entity.animation = entry->animation;
                entity.status = entry->status;
                if (entry->kind != EntityKind::Vehicle)
                    entity.vehicle = entry->vehicle;
            }
        }
        if (prediction_ && playerEntity_)
            rendered->apply_view(extensions(), *playerEntity_, world_units(prediction_->predicted()));
        else
            rendered->apply_view(extensions());
    }
    return rendered;
}

std::optional<InterpolatedWorld> Client::render_buffered_world(Clock::time_point now) {
    return render_world(interpolation_.playback_time(now));
}

std::optional<ClientNetworkStatistics> Client::network_statistics() const {
    if (state_ != ClientState::Active)
        return std::nullopt;
    SteamNetConnectionRealTimeStatus_t status{};
    if (network_.sockets().GetConnectionRealTimeStatus(connection_, &status, 0, nullptr) != k_EResultOK)
        return std::nullopt;
    return ClientNetworkStatistics{session_, pongs_, snapshot_ ? snapshot_->sequence : 0, rttMs_,
                                   status.m_nPing, status.m_flOutBytesPerSec, status.m_flInBytesPerSec,
                                   status.m_flOutPacketsPerSec, status.m_flInPacketsPerSec,
                                   status.m_cbPendingReliable, status.m_cbPendingUnreliable};
}

void Client::disconnect() {
    if (state_ == ClientState::Closed || state_ == ClientState::Failed ||
        state_ == ClientState::Disconnecting)
        return;
    if (state_ != ClientState::Active) {
        finish(ClientState::Closed, "Disconnected before handshake");
        return;
    }
    if (!(capabilities_ & p::graceful_disconnect_capability)) {
        finish(ClientState::Closed,
               "Disconnected locally; application acknowledgement not negotiated");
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
void Client::receive_world(std::expected<std::optional<CompleteWorld>, std::string_view> result) {
    if (!result) {
        finish(ClientState::Failed, std::string(result.error()));
    } else if (*result) {
        auto &world = **result;
        if (apply_latest_snapshot(snapshot_, std::move(world.positions))) {
            catalog_ = std::move(world.catalog);
            interpolation_.receive(*snapshot_, Clock::now(), catalog_);
        }
    }
}

bool Client::send_voice(const voice::Pcm &samples, voice::Channel channel) {
    if (mutedMicrophone_ || talk_ != Talk::Pressed || state_ != ClientState::Active || !(extensions() & p::voice_extension) ||
        !channel.valid() || voiceSequence_ == UINT32_MAX)
        return false;
    voice::Frame frame{session_, ++voiceSequence_, samples, channel};
    if (encoder_)
        frame.compressed = encoder_->compress(samples, channel);
    const auto bytes = voice::encode(frame);
    return network_.send_lane(connection_, bytes, voice::lane);
}

void Client::handle(const SteamNetworkingMessage_t &message) {
    if (message.m_cbSize < 0) {
        finish(ClientState::Failed, "Negative packet size");
        return;
    }
    ++receivedMessages_;
    receivedBytes_ += static_cast<std::uint64_t>(message.m_cbSize);
    if (message.m_idxLane == voice::lane) {
        if (state_ == ClientState::Active && (voiceSink_ || playbackSink_) && (extensions() & p::voice_extension)) {
            auto frame = voice::decode({static_cast<const std::uint8_t *>(message.m_pData),
                                              static_cast<std::size_t>(message.m_cbSize)});
            if (frame && frame->sender != session_ && !mutedPeers_.contains(frame->sender)) {
                const auto sender = frame->sender;
                if (streams_.size() >= 32 && !streams_.contains(sender))
                    streams_.erase(streams_.begin());
                auto &stream = streams_.try_emplace(sender, voiceDelay_).first->second;
                stream.push(std::move(*frame), Clock::now());
            }
        }
        return;
    }
    const bool awaitingWelcome = state_ == ClientState::Connecting || state_ == ClientState::Handshaking;
    const auto capabilities = awaitingWelcome ? options_.requestedCapabilities : capabilities_;
    auto packet = p::decode({static_cast<const std::uint8_t *>(message.m_pData),
                             static_cast<std::size_t>(message.m_cbSize)},
                            (capabilities & p::compressed_world_capability) != 0,
                            p::view_capabilities(capabilities, extensions_.value_or(options_.requestedExtensions)));
    if (!packet ||
        (p::reliable(p::type(*packet)) && !(message.m_nFlags & k_nSteamNetworkingSend_Reliable))) {
        finish(ClientState::Failed, "Invalid server packet");
        return;
    }
    if (const auto *fragment = std::get_if<p::WorldFragment>(&*packet)) {
        if (state_ == ClientState::Handshaking || state_ == ClientState::Connecting)
            return;
        if (!(capabilities_ & p::fragmented_world_capability) || fragment->session != session_ ||
            (message.m_nFlags & k_nSteamNetworkingSend_Reliable)) {
            finish(ClientState::Failed, "Invalid world fragment for this session");
            return;
        }
        if (state_ == ClientState::Active) {
            ++fragmentsReceived_;
            // The decoder only accepts compressed frames strictly smaller than the raw packet.
            const auto wire = static_cast<std::size_t>(message.m_cbSize);
            if (const auto raw = fragment->uncompressed_size(); wire < raw) {
                ++compressedFragments_;
                fragmentSavings_ += raw - wire;
            }
            receive_world(worldAssembly_.accept(*fragment,
                                                (capabilities_ & p::world_delta_capability) != 0));
        }
        return;
    }
    if (const auto *delta = std::get_if<p::WorldDelta>(&*packet)) {
        if (awaitingWelcome)
            return;
        if (!(capabilities_ & p::world_delta_capability) || delta->session != session_ ||
            (message.m_nFlags & k_nSteamNetworkingSend_Reliable)) {
            finish(ClientState::Failed, "Invalid world delta for this session");
            return;
        }
        if (state_ == ClientState::Active)
            receive_world(worldAssembly_.accept_delta(*delta));
        return;
    }
    if (auto *snapshot = std::get_if<p::PositionSnapshot>(&*packet)) {
        // Unreliable snapshots can arrive ahead of reliable SERVER_WELCOME.
        if (state_ == ClientState::Handshaking || state_ == ClientState::Connecting)
            return;
        if (!(capabilities_ & p::position_snapshot_capability) ||
            (capabilities_ & p::fragmented_world_capability) || snapshot->session != session_ ||
            (message.m_nFlags & k_nSteamNetworkingSend_Reliable)) {
            finish(ClientState::Failed, "Invalid position snapshot for this session");
            return;
        }
        if (state_ == ClientState::Active && apply_latest_snapshot(snapshot_, std::move(*snapshot)))
            interpolation_.receive(*snapshot_, Clock::now(), catalog_);
        return;
    }
    if (const auto *error = std::get_if<p::Error>(&*packet)) {
        errorCode_ = error->code;
        const bool attemptedResume = state_ == ClientState::Handshaking && reconnecting_ && resumeToken_;
        if (attemptedResume && error->code == p::ErrorCode::ResumeUnavailable &&
            !(options_.requiredCapabilities & (p::join_ticket_capability | p::resume_session_capability))) {
            // The original server may have restarted. A public client may negotiate a new session.
            resumeToken_.reset();
            resumeSession_ = 0;
            ++reconnectRemaining_;
            finish(ClientState::Failed, error->message, true);
            return;
        }
        finish(error->code == p::ErrorCode::ServerShutdown ? ClientState::Closed
                                                           : ClientState::Failed,
               error->message, error->code == p::ErrorCode::Timeout ||
                               (attemptedResume && error->code == p::ErrorCode::ResumePending));
        return;
    }
    if (state_ == ClientState::Handshaking) {
        // Heartbeats can also overtake the welcome if the reliable packet is retransmitted.
        if (std::holds_alternative<p::Ping>(*packet) ||
            std::holds_alternative<p::PlayerState>(*packet))
            return;
        const auto *welcome = std::get_if<p::ServerWelcome>(&*packet);
        const bool attemptedResume = reconnecting_ && resumeToken_;
        if (!welcome || welcome->nonce != nonce_ ||
            (welcome->capabilities & ~options_.requestedCapabilities) ||
            (welcome->capabilities & options_.requiredCapabilities) !=
                options_.requiredCapabilities ||
            (attemptedResume && (!welcome->resumeToken || welcome->session != resumeSession_)) ||
            (!attemptedResume && welcome->restoredPlayer)) {
            finish(ClientState::Failed, "Invalid handshake response");
            return;
        }
        session_ = welcome->session;
        heartbeatMs_ = welcome->heartbeatMs;
        timeoutMs_ = welcome->timeoutMs;
        capabilities_ = welcome->capabilities;
        if ((capabilities_ & p::extension_capability) &&
            !network_.send(connection_, p::Extensions{session_, options_.requestedExtensions})) {
            finish(ClientState::Failed, "Could not request world extensions");
            return;
        }
        reconnecting_ = false;
        resumeToken_ = welcome->resumeToken;
        resumeSession_ = resumeToken_ ? session_ : 0;
        reconnectRemaining_ = !resumeToken_ && (options_.requestedCapabilities & p::join_ticket_capability)
                                  ? 0 : options_.reconnectAttempts;
        if (const auto &restored = welcome->restoredPlayer) {
            playerEntity_ = restored->entity;
            vehicleSeat_ = restored->seat;
            if (restored->vehicle)
                vehicle_ = restored->vehicle;
            if (!restored->vehicle || restored->seat == p::driver_seat)
                prediction_.emplace(restored->position,
                                    restored->vehicle ? MoveMode::Drive : MoveMode::Walk);
        }
        lastActivity_ = lastPing_ = Clock::now();
        state_ = ClientState::Active;
        logger_->info("[CLIENT] Handshake complete; session {}", session_);
        return;
    }
    if (state_ != ClientState::Active && state_ != ClientState::Disconnecting) {
        finish(ClientState::Failed, "Unexpected server message");
        return;
    }
    if (const auto *clock = std::get_if<p::WorldClock>(&*packet)) {
        if (clock->session != session_ || !(capabilities_ & p::world_clock_capability) ||
            (worldClock_ && clock->revision <= worldClock_->revision)) {
            finish(ClientState::Failed, "Invalid world clock session or revision");
            return;
        }
        worldClock_ = *clock;
        return;
    }
    if (const auto *update = std::get_if<p::WeatherUpdate>(&*packet)) {
        if (update->session != session_ || !(capabilities_ & p::weather_capability) ||
            (weather_ && update->revision <= weather_->revision)) {
            finish(ClientState::Failed, "Invalid weather session or revision");
            return;
        }
        weather_ = *update;
        return;
    }
    if (const auto *update = std::get_if<p::EnvironmentUpdate>(&*packet)) {
        if (update->session != session_ || !(capabilities_ & p::environment_capability) ||
            (environment_ && update->revision <= environment_->revision)) {
            finish(ClientState::Failed, "Invalid environment session or revision");
            return;
        }
        environment_ = *update;
        return;
    }
    if (const auto *reply = std::get_if<p::Extensions>(&*packet)) {
        if (extensions_ || !(capabilities_ & p::extension_capability) || reply->session != session_ ||
            reply->mask != p::negotiated_extensions(reply->mask & options_.requestedExtensions)) {
            finish(ClientState::Failed, "Invalid extension response");
            return;
        }
        if ((reply->mask & p::voice_extension) && !network_.prioritize_control(connection_)) {
            finish(ClientState::Failed, "Voice lane unavailable");
            return;
        }
        extensions_ = reply->mask;
        logger_->info("[NET] Negotiated extensions={} compression={}", *extensions_,
                      (capabilities_ & p::compressed_world_capability) != 0);
        return;
    }
    if (const auto *event = std::get_if<p::WorldEvent>(&*packet)) {
        if (!(extensions() & p::world_events_extension) || event->session != session_) {
            finish(ClientState::Failed, "Invalid world event session");
            return;
        }
        if (state_ == ClientState::Active && worldEventSink_)
            worldEventSink_(*event);
        return;
    }
    if (const auto *event = std::get_if<p::PropInteraction>(&*packet)) {
        if (event->session != session_ || !(capabilities_ & p::interaction_capability)) {
            finish(ClientState::Failed, "Invalid prop interaction session");
            return;
        }
        if (state_ == ClientState::Active && interactionSink_)
            interactionSink_(*event);
        return;
    }
    if (const auto *event = std::get_if<p::ActorAction>(&*packet)) {
        if (event->session != session_ || !(capabilities_ & p::actor_action_capability) ||
            event->sequence != actionSequence_ + 1) {
            finish(ClientState::Failed, "Invalid actor action order or session");
            return;
        }
        actionSequence_ = event->sequence;
        if (state_ == ClientState::Active && actionSink_)
            actionSink_(*event);
        return;
    }
    if (const auto *event = std::get_if<p::ResourceEvent>(&*packet)) {
        if (event->session != session_ || !(capabilities_ & p::resource_events_capability)) {
            finish(ClientState::Failed, "Invalid resource event for this session");
            return;
        }
        if (state_ == ClientState::Active && resourceEventSink_ &&
            resourceInput_.allow(static_cast<std::size_t>(message.m_cbSize), Clock::now()))
            resourceEventSink_(*event);
        return;
    }
    if (const auto *assigned = std::get_if<p::PlayerAssigned>(&*packet)) {
        if (!(capabilities_ & p::player_movement_capability) || assigned->session != session_ ||
            playerEntity_) {
            finish(ClientState::Failed, "Invalid player assignment");
            return;
        }
        playerEntity_ = assigned->entity;
        const auto drives = (capabilities_ & p::vehicle_control_capability) != 0;
        prediction_.emplace(assigned->position, drives ? MoveMode::Drive : MoveMode::Walk);
        if (drives) {
            vehicle_ = assigned->entity;
            vehicleSeat_ = p::driver_seat;
        }
        logger_->info("[PLAYER] Controlling entity {} ({})", *playerEntity_,
                      drives ? "vehicle" : "player");
        return;
    }
    if (const auto *result = std::get_if<p::VehicleActionResult>(&*packet)) {
        receive_vehicle_result(*result);
        return;
    }
    if (auto *catalog = std::get_if<p::WorldCatalog>(&*packet)) {
        if (!(capabilities_ & p::world_catalog_capability) ||
            (capabilities_ & p::fragmented_world_capability) || catalog->session != session_) {
            finish(ClientState::Failed, "Invalid world catalog");
            return;
        }
        if (state_ == ClientState::Active)
            catalog_ = std::move(catalog->entries);
        return;
    }
    if (const auto *update = std::get_if<p::PlayerState>(&*packet)) {
        if (!(capabilities_ & p::player_movement_capability) || update->session != session_ ||
            (message.m_nFlags & k_nSteamNetworkingSend_Reliable)) {
            finish(ClientState::Failed, "Invalid authoritative player state");
            return;
        }
        // Unreliable state can arrive before a reliable assignment or seat transition.
        if (update->acknowledged > lastMoveSent_) {
            finish(ClientState::Failed, "Player state acknowledges unsent input");
            return;
        }
        if (prediction_ && state_ == ClientState::Active && !pendingVehicleAction_ &&
            (!transitionFence_ || update->acknowledged > *transitionFence_))
            prediction_->reconcile(update->acknowledged, update->position);
        return;
    }
    if (const auto *ping = std::get_if<p::Ping>(&*packet); ping && ping->session == session_) {
        // A heartbeat may still be queued after the server accepts our close request.
        if (state_ == ClientState::Disconnecting || !pings_.accept_request(ping->sequence))
            return;
        if (network_.send_heartbeat(connection_, p::Pong{session_, ping->sequence}) ==
            HeartbeatSend::Failed) {
            finish(ClientState::Failed, "Pong send failed");
            return;
        }
        lastActivity_ = Clock::now();
    } else if (const auto *pong = std::get_if<p::Pong>(&*packet);
               pong && pong->session == session_) {
        if (pong->clock.has_value() != ((capabilities_ & p::clock_sync_capability) != 0)) {
            finish(ClientState::Failed, "Unexpected clock stamps in heartbeat reply");
            return;
        }
        const auto received = Clock::now();
        Clock::time_point sent{};
        if (const auto rtt = pings_.acknowledge(pong->sequence, received,
                                                std::chrono::milliseconds(timeoutMs_), &sent)) {
            ++pongs_;
            lastActivity_ = received;
            rttMs_ = *rtt;
            interpolation_.observe_round_trip(received - sent);
            if (const auto &clock = pong->clock)
                clockOffset_.record(clock_microseconds(sent), clock->receivedUs, clock->sentUs,
                                    clock_microseconds(received));
            logger_->info("[CLIENT] RTT {:.2f} ms", *rttMs_);
        }
    } else
        finish(ClientState::Failed, "Unexpected message or wrong session");
}
void Client::poll() {
    if (state_ == ClientState::WaitingToReconnect) {
        if (Clock::now() < nextReconnect_)
            return;
        --reconnectRemaining_;
        reconnecting_ = true;
        try {
            open_connection(options_);
        } catch (const std::runtime_error &error) {
            finish(ClientState::Failed, error.what(), true);
        }
        return;
    }
    if (connection_ == k_HSteamNetConnection_Invalid)
        return;
    network_.pump();
    SteamNetConnectionInfo_t info{};
    if (!network_.sockets().GetConnectionInfo(connection_, &info)) {
        finish(ClientState::Failed, "Connection handle disappeared", true);
        return;
    }
    if (state_ == ClientState::Connecting &&
        info.m_eState == k_ESteamNetworkingConnectionState_Connected) {
        const p::Packet request = reconnecting_ && resumeToken_
            ? p::Packet{p::ClientResume{resumeSession_, nonce_, *resumeToken_}}
            : p::Packet{p::ClientHello{nonce_, name_, options_.requestedCapabilities,
                                       options_.requiredCapabilities, std::move(options_.joinTicket)}};
        if (!network_.send(connection_, request)) {
            finish(ClientState::Failed, "Handshake send failed", true);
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
    if ((voiceSink_ || playbackSink_) && state_ == ClientState::Active &&
        (!playbackSink_ || Clock::now() >= nextPlayback_)) {
        const auto now = Clock::now();
        std::vector<voice::Frame> ready;
        for (auto &[sender, stream] : streams_) {
            if (auto frame = stream.pop(now)) {
                mixer_.apply(*frame);
                ready.push_back(std::move(*frame));
            }
        }
        if (playbackSink_ && !ready.empty()) {
            const auto period = std::chrono::milliseconds(10);
            nextPlayback_ = (nextPlayback_ + period <= now ? now : nextPlayback_) + period;
            playbackSink_(voice::Mixer::combine(ready));
        }
        for (const auto &frame : ready)
            if (voiceSink_ && !mutedPeers_.contains(frame.sender))
                voiceSink_(frame);
    }
    if (info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer ||
        info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) {
        const bool acknowledged = state_ == ClientState::Disconnecting &&
                                  info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer &&
                                  info.m_eEndReason == 1000;
        transportEndReason_ = info.m_eEndReason;
        if (info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer &&
            info.m_eEndReason > 1000 &&
            info.m_eEndReason <= 1000 + static_cast<int>(p::ErrorCode::ResumePending))
            errorCode_ = static_cast<p::ErrorCode>(info.m_eEndReason - 1000);
        const bool retryable = errorCode_ ? *errorCode_ == p::ErrorCode::Timeout
                                         : info.m_eState ==
                                               k_ESteamNetworkingConnectionState_ProblemDetectedLocally;
        finish(acknowledged ? ClientState::Closed : ClientState::Failed,
               acknowledged ? "Disconnected cleanly" : transport_failure(info),
               retryable);
        return;
    }
    const auto now = Clock::now();
    if ((state_ == ClientState::Connecting || state_ == ClientState::Handshaking) &&
        now - started_ >= std::chrono::seconds(6)) {
        errorCode_ = p::ErrorCode::HandshakeTimeout;
        finish(ClientState::Failed, "Connection or handshake timeout", true);
    } else if (state_ == ClientState::Active) {
        if (now - lastActivity_ >= std::chrono::milliseconds(timeoutMs_)) {
            errorCode_ = p::ErrorCode::Timeout;
            finish(ClientState::Failed, "Server heartbeat timeout", true);
        } else if (pendingVehicleAction_ &&
                 now - pendingVehicleAction_->sent >= std::chrono::milliseconds(timeoutMs_))
            finish(ClientState::Failed, "Vehicle action acknowledgement timeout");
        else if (now - lastPing_ >= std::chrono::milliseconds(heartbeatMs_))
            ping();
    } else if (state_ == ClientState::Disconnecting &&
               now - disconnectStarted_ >= std::chrono::seconds(2)) {
        finish(ClientState::Failed, "Disconnect acknowledgement timeout");
    }
}
} // namespace vimp
// ROCLIC
