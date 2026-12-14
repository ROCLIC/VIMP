// ROCLIC
#include "server/server.hpp"
#include "adapters/interface/game_adapter.hpp"
#include "engine/synchronization/positions.hpp"
#include "server/join_tickets.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <stdexcept>
#include <thread>
// ROCLIC

namespace vimp {
namespace p = protocol;
namespace {
constexpr auto idleWorldRefreshInterval = std::chrono::milliseconds(500);
constexpr std::int64_t boardingRadiusMm = 6000;
EntityId world_entity_id(const p::WorldEntity &entity) { return entity.position.id; }

std::optional<std::int64_t> boarding_distance(MotionPoint from, MotionPoint to) {
    const auto dx = std::int64_t{from.xMm} - to.xMm;
    const auto dy = std::int64_t{from.yMm} - to.yMm;
    const auto dz = std::int64_t{from.zMm} - to.zMm;
    if (dx < -boardingRadiusMm || dx > boardingRadiusMm || dy < -boardingRadiusMm ||
        dy > boardingRadiusMm || dz < -boardingRadiusMm || dz > boardingRadiusMm)
        return std::nullopt;
    const auto squared = dx * dx + dy * dy + dz * dz;
    if (squared > boardingRadiusMm * boardingRadiusMm)
        return std::nullopt;
    return squared;
}

std::vector<p::PreparedWorldFragment> prepare_fragments(std::span<const p::WorldEntity> world,
                                                        std::uint64_t sequence) {
    std::vector<p::PreparedWorldFragment> fragments;
    fragments.reserve(std::max(std::size_t{1}, (world.size() + p::world_fragment_capacity - 1) /
                                                   p::world_fragment_capacity));
    for (std::size_t start = 0;; start += p::world_fragment_capacity) {
        const auto count = std::min(world.size() - start, p::world_fragment_capacity);
        const auto entities = world.subspan(start, count);
        fragments.emplace_back(p::WorldFragment{0,
                                                sequence,
                                                static_cast<std::uint8_t>(world.size()),
                                                static_cast<std::uint8_t>(start),
                                                {entities.begin(), entities.end()}});
        if (start + count == world.size())
            return fragments;
    }
}

struct LegacyWorld {
    p::PositionSnapshot snapshot;
    std::vector<p::CatalogEntity> catalog;
};

LegacyWorld legacy_world(std::span<const p::WorldEntity> visible, std::uint64_t sequence) {
    LegacyWorld result{{0, sequence, {}}, {}};
    result.catalog.reserve(visible.size());
    result.snapshot.entities.reserve(visible.size());
    for (const auto &entity : visible) {
        result.snapshot.entities.push_back(entity.position);
        if (entity.kind != EntityKind::Unknown)
            result.catalog.push_back({entity.position.id, entity.kind});
    }
    return result;
}
} // namespace
Server::Server(NetworkRuntime &network, ServerConfig config, std::shared_ptr<spdlog::logger> logger,
               IGameAdapter *world, std::optional<EntityId> vehicle, JoinTickets *tickets)
    : network_(network), config_(std::move(config)), logger_(std::move(logger)), world_(world),
      tickets_(tickets) {
    config_.validate();
    if (world_ && config_.interestRadius)
        interest_.emplace(config_.interestRadius);
    sessions_.reserve(config_.maxPlayers);
    if (!logger_)
        throw std::invalid_argument("Server requires a logger");
    if (vehicle)
        set_drivable_vehicles(std::span(&*vehicle, 1));
}
void Server::set_drivable_vehicles(std::span<const EntityId> vehicles) {
    if (running())
        throw std::logic_error("Cannot reconfigure vehicle seats while the server is running");
    if (vehicles.empty()) {
        vehicles_.clear();
        return;
    }
    if (!world_)
        throw std::invalid_argument("Vehicle control requires a world");
    const auto entities = world_->entities();
    if (vehicles.size() > entities.size())
        throw std::invalid_argument("Vehicle seats exceed the available entities");
    std::vector<Vehicle> fleet;
    fleet.reserve(vehicles.size());
    for (const auto id : vehicles) {
        const auto entity = std::ranges::find(entities, id, &Entity::id);
        if (entity == entities.end() || entity->kind != EntityKind::Vehicle ||
            std::ranges::find(fleet, id, &Vehicle::entity) != fleet.end())
            throw std::invalid_argument("Each vehicle seat requires a distinct vehicle entity");
        fleet.push_back({id});
    }
    vehicles_ = std::move(fleet);
}
Server::~Server() {
    try {
        stop();
    } catch (...) {
    }
}
void Server::start() {
    if (running())
        throw std::logic_error("Server already running");
    stopping_ = false;
    nextSnapshot_ = {};
    invalidWorldReported_ = false;
    SteamNetworkingIPAddr address{};
    if (!address.ParseString(config_.host.c_str()))
        throw std::invalid_argument("Invalid bind address");
    address.m_port = config_.port;
    auto options = NetworkRuntime::connection_options();
    SteamNetworkingConfigValue_t callback{}, userData{};
    callback.SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged,
                    reinterpret_cast<void *>(connection_callback));
    userData.SetInt64(k_ESteamNetworkingConfig_ConnectionUserData,
                      static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(this)));
    options.push_back(callback);
    options.push_back(userData);
    pollGroup_ = network_.sockets().CreatePollGroup();
    if (pollGroup_ == k_HSteamNetPollGroup_Invalid)
        throw std::runtime_error("Cannot create poll group");
    listener_ = network_.sockets().CreateListenSocketIP(address, static_cast<int>(options.size()),
                                                        options.data());
    if (!running()) {
        network_.sockets().DestroyPollGroup(pollGroup_);
        pollGroup_ = k_HSteamNetPollGroup_Invalid;
        throw std::runtime_error("Cannot listen on " + config_.host + ":" +
                                 std::to_string(config_.port));
    }
    logger_->info("[SERVER] {}", config_.serverName);
    logger_->info("[SERVER] Listening on {}:{}", config_.host, config_.port);
    logger_->info("[SERVER] Waiting for connections...");
}
void Server::connection_callback(SteamNetConnectionStatusChangedCallback_t *info) {
    // Query current userdata: callback snapshots can contain obsolete values.
    const auto data = SteamNetworkingSockets()->GetConnectionUserData(info->m_hConn);
    if (data == -1 || data == 0)
        return;
    auto *server = reinterpret_cast<Server *>(static_cast<std::intptr_t>(data));
    server->connection_changed(*info);
}
void Server::connection_changed(const SteamNetConnectionStatusChangedCallback_t &info) {
    const auto connection = info.m_hConn;
    if (info.m_info.m_eState == k_ESteamNetworkingConnectionState_Connecting) {
        if (!running() || stopping_ || peers_.size() >= config_.maxPlayers) {
            network_.sockets().CloseConnection(connection,
                                               1000 + static_cast<int>(p::ErrorCode::ServerFull),
                                               "Server full or stopping", false);
            return;
        }
        if (peers_.contains(connection))
            return;
        if (network_.sockets().AcceptConnection(connection) != k_EResultOK ||
            !network_.sockets().SetConnectionPollGroup(connection, pollGroup_)) {
            network_.sockets().CloseConnection(connection, 1008, "Accept failed", false);
            return;
        }
        peers_.try_emplace(connection, config_, Clock::now());
    } else if (info.m_info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer ||
               info.m_info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) {
        close(connection, "Transport closed", false);
    }
}
void Server::record_player_change(PlayerChangeKind kind, PlayerSession session) {
    playerChanges_.push_back({kind, std::move(session)});
    if (playerChanges_.size() > player_history_limit)
        playerChanges_.pop_front();
    ++rosterRevision_;
}

void Server::close(HSteamNetConnection connection, const char *reason, bool linger,
                   int reasonCode) {
    const auto it = peers_.find(connection);
    if (it != peers_.end()) {
        if (const auto &player = it->second.player) {
            release_seat(*player, connection);
            if (player->character)
                world_->despawn_entity(player->character);
        }
        if (it->second.session) {
            // Accepted sessions are appended in ID order and removed here.
            const auto session =
                std::ranges::lower_bound(sessions_, it->second.session, {}, &PlayerSession::id);
            record_player_change(PlayerChangeKind::Left, std::move(*session));
            sessions_.erase(session);
            ++stats_.disconnections;
            logger_->info("[PLAYER] Client {} disconnected: {}", it->second.session, reason);
        }
        peers_.erase(it);
    }
    network_.sockets().SetConnectionUserData(connection, -1);
    network_.sockets().CloseConnection(connection, reasonCode, reason, linger);
}
void Server::drop(HSteamNetConnection connection, p::ErrorCode code, const char *reason) {
    network_.send(connection, p::Error{code, reason});
    network_.sockets().FlushMessagesOnConnection(connection);
    close(connection, reason, true, 1000 + static_cast<int>(code));
}
bool Server::send_resource_event(const p::ResourceEvent &event) {
    if (!p::valid_resource_event(event))
        return false;
    for (auto &[connection, peer] : peers_) {
        if (peer.session == event.session && (peer.capabilities & p::resource_events_capability))
            return peer.resourceOutput.allow(p::max_packet_size, Clock::now()) &&
                   network_.send(connection, event);
    }
    return false;
}

void Server::handle(HSteamNetConnection connection, const SteamNetworkingMessage_t &message) {
    auto it = peers_.find(connection);
    if (it == peers_.end())
        return;
    auto &peer = it->second;
    const auto now = Clock::now();
    if (message.m_cbSize < 0 ||
        !peer.traffic.allow(static_cast<std::size_t>(message.m_cbSize), now)) {
        ++stats_.rateLimited;
        drop(connection, p::ErrorCode::RateLimit, "Traffic limit exceeded");
        return;
    }
    auto decoded = p::decode({static_cast<const std::uint8_t *>(message.m_pData),
                              static_cast<std::size_t>(message.m_cbSize)});
    if (!decoded ||
        (p::reliable(p::type(*decoded)) && !(message.m_nFlags & k_nSteamNetworkingSend_Reliable))) {
        ++stats_.invalidPackets;
        drop(connection, p::ErrorCode::InvalidPacket, "Invalid packet");
        return;
    }
    if (!peer.session) {
        auto *hello = std::get_if<p::ClientHello>(&*decoded);
        if (!hello) {
            ++stats_.invalidPackets;
            drop(connection, p::ErrorCode::UnexpectedMessage, "Expected CLIENT_HELLO");
            return;
        }
        auto supported = world_ ? p::world_capabilities | p::compressed_world_capability
                                : p::base_capabilities;
        if (resourceEventSink_)
            supported |= p::resource_events_capability;
        if (vehicles_.empty())
            supported &= ~p::vehicle_control_capability;
        else
            supported |= p::vehicle_seating_capability;
        if (tickets_)
            supported |= p::join_ticket_capability;
        else
            supported &= ~p::join_ticket_capability;
        if (hello->requiredCapabilities & ~supported) {
            ++stats_.handshakeRejected;
            drop(connection, p::ErrorCode::UnsupportedCapabilities,
                 "Required capabilities unavailable");
            return;
        }
        auto capabilities = hello->requestedCapabilities & supported;
        if (nextSession_ == std::numeric_limits<std::uint64_t>::max()) {
            drop(connection, p::ErrorCode::InternalError, "Session identifiers exhausted");
            return;
        }
        if (tickets_ && !tickets_->accept(hello->name, hello->joinTicket)) {
            ++stats_.handshakeRejected;
            drop(connection, p::ErrorCode::AuthenticationFailed, "A valid invitation is required");
            return;
        }
        if ((capabilities & p::fragmented_world_capability) &&
            !network_.prioritize_control(connection)) {
            drop(connection, p::ErrorCode::InternalError, "Cannot configure snapshot priority");
            return;
        }
        if (capabilities & p::vehicle_control_capability) {
            for (auto &car : vehicles_) {
                if (car.occupants[p::driver_seat] != k_HSteamNetConnection_Invalid)
                    continue;
                const auto position = world_->position(car.entity);
                if (!position)
                    continue;
                const auto point = quantize_position(*position);
                if (!point) {
                    drop(connection, p::ErrorCode::InternalError, "Invalid vehicle position");
                    return;
                }
                EntityId character = 0;
                if (capabilities & p::vehicle_seating_capability) {
                    character = world_->spawn_entity(*position, EntityKind::Player).value_or(0);
                    if (!character) {
                        if (hello->requiredCapabilities & p::vehicle_seating_capability) {
                            ++stats_.handshakeRejected;
                            drop(connection, p::ErrorCode::ServerFull, "No free player entity slots");
                            return;
                        }
                        capabilities &= ~p::vehicle_seating_capability;
                    }
                }
                peer.player.emplace(Player{character, *point, 0, 0, now, {}, car.entity, p::driver_seat});
                car.occupants[p::driver_seat] = connection;
                break;
            }
            if (!peer.player) {
                if (hello->requiredCapabilities & p::vehicle_control_capability) {
                    ++stats_.handshakeRejected;
                    drop(connection, p::ErrorCode::ServerFull, "Vehicle is unavailable");
                    return;
                }
                capabilities &= ~p::vehicle_control_capability;
            }
        }
        if ((capabilities & p::player_movement_capability) && !peer.player) {
            const auto entity = world_->spawn_entity({}, EntityKind::Player);
            if (entity) {
                peer.player.emplace(Player{*entity, {}, 0, 0, now, {}});
            } else if (hello->requiredCapabilities & p::player_movement_capability) {
                ++stats_.handshakeRejected;
                drop(connection, p::ErrorCode::ServerFull, "No free player entity slots");
                return;
            } else {
                capabilities &= ~(p::player_movement_capability | p::vehicle_seating_capability);
            }
        }
        const auto session = nextSession_++;
        if (!network_.send(connection,
                           p::ServerWelcome{session, hello->nonce, config_.heartbeatIntervalMs,
                                            config_.clientTimeoutMs, capabilities})) {
            close(connection, "Welcome send failed", false);
            return;
        }
        if (peer.player &&
            !network_.send(connection, p::PlayerAssigned{session, peer.player->controlled_entity(),
                                                         peer.player->position})) {
            close(connection, "Player assignment send failed", false);
            return;
        }
        sessions_.push_back({session, std::move(hello->name)});
        record_player_change(PlayerChangeKind::Joined, sessions_.back());
        peer.session = session;
        peer.capabilities = capabilities;
        peer.lastActivity = now;
        peer.lastPing = now;
        ++stats_.sessions;
        logger_->info("[PLAYER] Client {} connected", session);
        if (tickets_)
            logger_->info("[AUTH] Session {} verified for {}", session, sessions_.back().name);
        return;
    }
    if (const auto *ping = std::get_if<p::Ping>(&*decoded); ping && ping->session == peer.session) {
        if (!network_.send(connection, p::Pong{peer.session, ping->sequence})) {
            close(connection, "Pong send failed", false);
            return;
        }
        peer.lastActivity = now;
    } else if (const auto *pong = std::get_if<p::Pong>(&*decoded);
               pong && pong->session == peer.session) {
        if (const auto rtt = peer.pings.acknowledge(
                pong->sequence, now, std::chrono::milliseconds(config_.clientTimeoutMs))) {
            peer.lastActivity = now;
            lastRttMs_ = *rtt;
            ++stats_.pongs;
        }
    } else if (const auto *disconnect = std::get_if<p::ClientDisconnect>(&*decoded);
               disconnect && disconnect->session == peer.session &&
               (peer.capabilities & p::graceful_disconnect_capability)) {
        ++stats_.disconnectRequests;
        close(connection, "Client requested disconnect", false);
    } else if (const auto *event = std::get_if<p::ResourceEvent>(&*decoded);
               event && event->session == peer.session &&
               (peer.capabilities & p::resource_events_capability) && resourceEventSink_) {
        if (!peer.resourceInput.allow(static_cast<std::size_t>(message.m_cbSize), now)) {
            ++stats_.rateLimited;
            return;
        }
        resourceEventSink_(*event);
    } else if (const auto *action = std::get_if<p::VehicleAction>(&*decoded);
               action && action->session == peer.session && peer.player &&
               (peer.capabilities & p::vehicle_seating_capability)) {
        if (action->request != peer.lastVehicleRequest + 1) {
            ++stats_.invalidPackets;
            drop(connection, p::ErrorCode::UnexpectedMessage, "Vehicle request out of order");
            return;
        }
        peer.lastVehicleRequest = action->request;
        auto &player = *peer.player;
        const auto status = change_seat(player, connection, *action);
        if (status == p::VehicleActionStatus::Applied) {
            player.pending.clear();
            player.acknowledged = player.lastReceived;
            player.nextMove = now;
            peer.interestSent = false;
        }
        if (!network_.send(connection,
                           p::VehicleActionResult{peer.session, action->request, status, player.acknowledged,
                                                  player.controlled_entity(), player.vehicle,
                                                  player.seat, player.position}))
            close(connection, "Vehicle action reply failed", false);
        return;
    } else if (const auto *input = std::get_if<p::MoveInput>(&*decoded);
               input && input->session == peer.session && peer.player && !peer.player->passenger()) {
        auto &player = *peer.player;
        if (input->sequence != player.lastReceived + 1) {
            ++stats_.invalidPackets;
            drop(connection, p::ErrorCode::UnexpectedMessage, "Movement sequence out of order");
            return;
        }
        if (player.pending.size() >= max_pending_moves) {
            ++stats_.rateLimited;
            drop(connection, p::ErrorCode::RateLimit, "Movement queue is full");
            return;
        }
        player.pending.push_back({input->sequence, input->direction});
        player.lastReceived = input->sequence;
    } else {
        ++stats_.invalidPackets;
        drop(connection, p::ErrorCode::UnexpectedMessage, "Unexpected message or wrong session");
    }
}
void Server::release_seat(const Player &player, HSteamNetConnection connection) {
    if (!player.vehicle)
        return;
    auto car = std::ranges::find(vehicles_, player.vehicle, &Vehicle::entity);
    if (car != vehicles_.end() && car->occupants[player.seat] == connection)
        car->occupants[player.seat] = k_HSteamNetConnection_Invalid;
}

p::VehicleActionStatus Server::change_seat(Player &player, HSteamNetConnection connection,
                                           const p::VehicleAction &action) {
    using Status = p::VehicleActionStatus;
    if (action.action == p::VehicleActionKind::Exit) {
        if (!player.vehicle)
            return Status::NotSeated;
        const auto current = world_->position(player.vehicle);
        auto exit = current ? quantize_position(*current) : std::nullopt;
        if (!exit)
            return Status::Unavailable;
        constexpr std::int32_t step = 1000;
        exit->xMm += exit->xMm <= p::max_position_mm - step ? step : -step;
        if (!world_->update_entity(player.character, world_units(*exit)))
            return Status::Unavailable;
        release_seat(player, connection);
        player.position = *exit;
        player.vehicle = 0;
        player.seat = p::no_vehicle_seat;
        return Status::Applied;
    }
    if (player.vehicle)
        return Status::AlreadySeated;

    Vehicle *chosen = nullptr;
    std::uint8_t chosenSeat = p::no_vehicle_seat;
    MotionPoint chosenPosition{};
    auto bestDistance = std::numeric_limits<std::int64_t>::max();
    auto failure = Status::Unavailable;
    const auto driving = action.action == p::VehicleActionKind::EnterDriver;
    for (auto &car : vehicles_) {
        if (action.vehicle && action.vehicle != car.entity)
            continue;
        const auto position = world_->position(car.entity);
        const auto point = position ? quantize_position(*position) : std::nullopt;
        if (!point)
            continue;
        const auto distance = boarding_distance(player.position, *point);
        if (!distance) {
            if (failure == Status::Unavailable)
                failure = Status::TooFar;
            continue;
        }
        failure = Status::Occupied;
        const auto begin = driving ? car.occupants.begin() : car.occupants.begin() + 1;
        const auto end = driving ? begin + 1 : car.occupants.end();
        const auto free = std::find(begin, end, k_HSteamNetConnection_Invalid);
        if (free == end || *distance >= bestDistance)
            continue;
        chosen = &car;
        chosenSeat = static_cast<std::uint8_t>(free - car.occupants.begin());
        chosenPosition = *point;
        bestDistance = *distance;
    }
    if (!chosen)
        return failure;
    if (!world_->update_entity(player.character, world_units(chosenPosition)))
        return Status::Unavailable;
    chosen->occupants[chosenSeat] = connection;
    player.vehicle = chosen->entity;
    player.seat = chosenSeat;
    player.position = chosenPosition;
    return Status::Applied;
}

void Server::update_seated_characters() {
    for (const auto &car : vehicles_) {
        if (std::ranges::all_of(car.occupants, [](auto connection) {
                return connection == k_HSteamNetConnection_Invalid;
            }))
            continue;
        const auto position = world_->position(car.entity);
        const auto point = position ? quantize_position(*position) : std::nullopt;
        for (const auto connection : car.occupants) {
            if (connection == k_HSteamNetConnection_Invalid)
                continue;
            const auto peer = peers_.find(connection);
            if (peer == peers_.end() || !peer->second.player || !peer->second.player->character)
                continue;
            auto &player = *peer->second.player;
            if (!point || !world_->update_entity(player.character, *position)) {
                drop(connection, p::ErrorCode::InternalError, "Vehicle seat is no longer available");
                continue;
            }
            player.position = *point;
        }
    }
}

bool Server::process_movement(Player &player, Clock::time_point now) {
    if (player.passenger() || now < player.nextMove)
        return true;
    if (player.pending.empty()) {
        player.nextMove = now;
        return true;
    }
    // The server clock determines the amount of movement, even if inputs arrive in a burst.
    player.nextMove = std::max(now, player.nextMove + movement_interval);
    const auto command = player.pending.front();
    const auto position = advance_position(player.position, command.direction,
                                           player.driving() ? MoveMode::Drive : MoveMode::Walk);
    if (!world_->update_entity(player.controlled_entity(), world_units(position)))
        return false;
    player.pending.pop_front();
    player.position = position;
    player.acknowledged = command.sequence;
    return true;
}
void Server::broadcast_positions(Clock::time_point now) {
    if (!world_ || now < nextSnapshot_)
        return;
    const auto observes = [](const auto &entry) {
        return (entry.second.capabilities & p::position_snapshot_capability) != 0;
    };
    const auto subscribed = [&observes](const auto &entry) {
        return observes(entry) || entry.second.player.has_value();
    };
    if (std::ranges::none_of(peers_, subscribed))
        return;
    // Round up and send at most once per poll, including after a delayed tick.
    nextSnapshot_ = now + std::chrono::milliseconds((1000U + config_.snapshotRateHz - 1) /
                                                    config_.snapshotRateHz);
    for (const auto &[connection, peer] : peers_) {
        if (peer.player && !peer.player->passenger())
            network_.send(connection, p::PlayerState{peer.session, peer.player->acknowledged,
                                                     peer.player->position});
    }
    if (std::ranges::none_of(peers_, observes))
        return;
    auto world = capture_world(world_->entities(),
                               interest_ ? max_simulated_entities : p::max_world_entities);
    if (!world) {
        if (!invalidWorldReported_)
            logger_->warn("[WORLD] {}", world.error());
        invalidWorldReported_ = true;
        return;
    }
    invalidWorldReported_ = false;
    if (*world != lastWorld_) {
        lastWorld_ = std::move(*world);
        ++worldRevision_;
        if (interest_)
            interest_->rebuild(lastWorld_);
    }
    const auto sequence = ++snapshotSequence_;
    if (interest_) {
        broadcast_interest_world(now, sequence);
        return;
    }
    broadcast_fragmented_world(now, sequence);
    if (std::ranges::any_of(peers_, [&observes](const auto &entry) {
            return observes(entry) && !(entry.second.capabilities & p::fragmented_world_capability);
        }))
        broadcast_legacy_world(sequence);
}
void Server::broadcast_fragmented_world(Clock::time_point now, std::uint64_t sequence) {
    const auto due = [this, now](const auto &entry) {
        const auto &peer = entry.second;
        return (peer.capabilities & p::fragmented_world_capability) &&
               (!(peer.capabilities & p::idle_world_capability) ||
                peer.worldRevisionSent != worldRevision_ || now >= peer.nextWorldRefresh);
    };
    if (std::ranges::none_of(peers_, due))
        return;

    auto fragments = prepare_fragments(lastWorld_, sequence);
    stats_.worldFragmentsEncoded += fragments.size();
    for (auto &entry : peers_) {
        if (!due(entry))
            continue;
        auto &[connection, peer] = entry;
        send_fragments(connection, peer, fragments, now);
    }
}
bool Server::send_fragments(HSteamNetConnection connection, Peer &peer,
                            std::span<p::PreparedWorldFragment> fragments, Clock::time_point now) {
    const bool compress = (peer.capabilities & p::compressed_world_capability) != 0;
    for (auto &fragment : fragments) {
        if (!network_.send_world_fragment(connection, fragment, peer.session, compress))
            return false;
        ++stats_.worldFragmentsSent;
        stats_.worldFragmentBytes += fragment.size(compress);
    }
    peer.worldRevisionSent = worldRevision_;
    peer.nextWorldRefresh = now + idleWorldRefreshInterval;
    return true;
}

void Server::broadcast_interest_world(Clock::time_point now, std::uint64_t sequence) {
    // Within this snapshot the sorted IDs identify the complete view, including its positions.
    std::map<std::vector<EntityId>, std::vector<p::PreparedWorldFragment>> encodedViews;
    std::vector<EntityId> ids;
    for (auto &[connection, peer] : peers_) {
        if (!(peer.capabilities & p::position_snapshot_capability))
            continue;
        const auto fragmented = (peer.capabilities & p::fragmented_world_capability) != 0;
        const auto maySkip = fragmented && (peer.capabilities & p::idle_world_capability) &&
                             peer.interestSent && now < peer.nextWorldRefresh;
        if (maySkip && peer.worldRevisionSent == worldRevision_)
            continue;
        const auto center = peer.player ? peer.player->position : MotionPoint{};
        const auto owned = peer.player ? peer.player->controlled_entity() : 0;
        const auto vehicle = peer.player ? peer.player->vehicle : 0;
        auto visible =
            interest_->select(lastWorld_, center, owned, peer.interestWorld,
                              fragmented ? p::max_world_entities : p::max_snapshot_entities,
                              vehicle);
        if (fragmented) {
            if (maySkip && visible == peer.interestWorld) {
                peer.worldRevisionSent = worldRevision_;
                continue;
            }
            ids.clear();
            for (const auto &entity : visible)
                ids.push_back(entity.position.id);
            const auto [view, added] = encodedViews.try_emplace(ids);
            if (added) {
                view->second = prepare_fragments(visible, sequence);
                stats_.worldFragmentsEncoded += view->second.size();
            }
            if (!send_fragments(connection, peer, view->second, now))
                continue;
            peer.interestSent = true;
        } else if (!send_legacy_view(connection, peer, visible, sequence)) {
            continue;
        }
        peer.interestWorld = std::move(visible);
    }
}

bool Server::send_legacy_view(HSteamNetConnection connection, Peer &peer,
                              std::span<const p::WorldEntity> visible, std::uint64_t sequence) {
    auto legacy = legacy_world(visible, sequence);
    if ((peer.capabilities & p::world_catalog_capability) && legacy.catalog != peer.interestCatalog) {
        if (!network_.send(connection, p::WorldCatalog{peer.session, legacy.catalog}))
            return false;
        peer.interestCatalog = std::move(legacy.catalog);
    }
    legacy.snapshot.session = peer.session;
    return network_.send(connection, legacy.snapshot);
}

void Server::broadcast_legacy_world(std::uint64_t sequence) {
    const auto legacySize = std::min(lastWorld_.size(), p::max_snapshot_entities);
    auto legacy = legacy_world(std::span(lastWorld_).first(legacySize), sequence);
    p::Packet packet = std::move(legacy.snapshot);
    auto &snapshot = std::get<p::PositionSnapshot>(packet);
    if (catalog_ != legacy.catalog) {
        catalog_ = std::move(legacy.catalog);
        ++catalogRevision_;
    }
    for (auto &[connection, peer] : peers_) {
        if (!(peer.capabilities & p::position_snapshot_capability) ||
            (peer.capabilities & p::fragmented_world_capability))
            continue;
        if ((peer.capabilities & p::vehicle_seating_capability) && peer.player) {
            // Keep the seated avatar and its vehicle in the narrow snapshot format.
            std::array<p::WorldEntity, p::max_snapshot_entities> selected{};
            std::size_t count = 0;
            const auto owned = peer.player->controlled_entity();
            const auto vehicle = peer.player->vehicle;
            for (const auto id : {owned, vehicle == owned ? EntityId{} : vehicle}) {
                const auto found = std::ranges::lower_bound(lastWorld_, id, {}, world_entity_id);
                if (found != lastWorld_.end() && found->position.id == id)
                    selected[count++] = *found;
            }
            for (const auto &entity : lastWorld_) {
                if (count == selected.size())
                    break;
                if (entity.position.id != owned && entity.position.id != vehicle)
                    selected[count++] = entity;
            }
            const auto view = std::span(selected).first(count);
            std::ranges::sort(view, {}, world_entity_id);
            send_legacy_view(connection, peer, view, sequence);
            continue;
        }
        snapshot.session = peer.session;
        if ((peer.capabilities & p::world_catalog_capability) &&
            peer.catalogSent != catalogRevision_ &&
            network_.send(connection, p::WorldCatalog{snapshot.session, catalog_})) {
            peer.catalogSent = catalogRevision_;
        }
        // A later full snapshot supersedes a lost or throttled datagram.
        network_.send(connection, packet);
    }
}
void Server::poll(ServerPollTiming *timing) {
    if (!running())
        return;
    const auto started = timing ? Clock::now() : Clock::time_point{};
    network_.pump();
    constexpr int batchSize = 32;
    // The per-tick budget is independent of the number of transport calls.
    for (int remaining = 256; remaining > 0;) {
        std::array<SteamNetworkingMessage_t *, batchSize> raw{};
        ++stats_.receiveCalls;
        const auto count = network_.sockets().ReceiveMessagesOnPollGroup(
            pollGroup_, raw.data(), std::min(remaining, batchSize));
        if (count < 0)
            throw std::runtime_error("Receive on poll group failed");
        if (!count)
            break;
        const auto size = static_cast<std::size_t>(count);
        stats_.receivedMessages += size;
        std::array<MessagePtr, batchSize> messages;
        for (std::size_t i = 0; i < size; ++i)
            messages[i].reset(raw[i]);
        for (std::size_t i = 0; i < size; ++i)
            handle(messages[i]->m_conn, *messages[i]);
        remaining -= count;
    }
    const auto now = Clock::now();
    std::vector<std::pair<HSteamNetConnection, p::ErrorCode>> expired;
    for (auto &[connection, peer] : peers_) {
        if (!peer.session) {
            if (now - peer.connected >= std::chrono::milliseconds(config_.handshakeTimeoutMs))
                expired.emplace_back(connection, p::ErrorCode::HandshakeTimeout);
        } else if (now - peer.lastActivity >= std::chrono::milliseconds(config_.clientTimeoutMs)) {
            expired.emplace_back(connection, p::ErrorCode::Timeout);
        } else if (peer.player && !process_movement(*peer.player, now)) {
            expired.emplace_back(connection, p::ErrorCode::InternalError);
        } else if (now - peer.lastPing >= std::chrono::milliseconds(config_.heartbeatIntervalMs)) {
            // Keep a bounded history so delayed replies survive subsequent heartbeat sends.
            const auto sequence = peer.pings.issue(now);
            peer.lastPing = now;
            if (!network_.send(connection, p::Ping{peer.session, sequence}))
                expired.emplace_back(connection, p::ErrorCode::InternalError);
        }
    }
    for (const auto &[connection, code] : expired) {
        if (code != p::ErrorCode::InternalError)
            ++stats_.timeouts;
        drop(connection, code,
             code == p::ErrorCode::HandshakeTimeout ? "Handshake timeout"
             : code == p::ErrorCode::Timeout        ? "Heartbeat timeout"
                                                    : "Session update failed");
    }
    update_seated_characters();
    const auto replicationStarted = Clock::now();
    broadcast_positions(replicationStarted);
    if (timing) {
        timing->receive = now - started;
        timing->sessions = replicationStarted - now;
        timing->replication = Clock::now() - replicationStarted;
    }
}
void Server::stop() {
    if (!running())
        return;
    stopping_ = true;
    for (const auto &[connection, peer] : peers_) {
        (void)peer;
        network_.send(connection, p::Error{p::ErrorCode::ServerShutdown, "Server shutting down"});
        network_.sockets().FlushMessagesOnConnection(connection);
    }
    // Bound the reliable drain. Transport acknowledgements are handled by GNS worker threads.
    const auto deadline = Clock::now() + std::chrono::milliseconds(250);
    while (Clock::now() < deadline) {
        bool pending = false;
        for (const auto &[connection, peer] : peers_) {
            (void)peer;
            SteamNetConnectionRealTimeStatus_t status{};
            if (network_.sockets().GetConnectionRealTimeStatus(connection, &status, 0, nullptr) ==
                k_EResultOK)
                pending |= status.m_cbPendingReliable > 0 || status.m_cbSentUnackedReliable > 0;
        }
        if (!pending)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    while (!peers_.empty())
        close(peers_.begin()->first, "Server shutdown", false);
    network_.sockets().CloseListenSocket(listener_);
    listener_ = k_HSteamListenSocket_Invalid;
    network_.sockets().DestroyPollGroup(pollGroup_);
    pollGroup_ = k_HSteamNetPollGroup_Invalid;
    network_.pump();
    logger_->info("[SERVER] Stopped cleanly");
}
} // namespace vimp
// ROCLIC
