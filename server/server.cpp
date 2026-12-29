// ROCLIC
#include "server/server.hpp"
#include "adapters/interface/game_adapter.hpp"
#include "engine/networking/clock_offset.hpp"
#include "engine/synchronization/positions.hpp"
#include "server/join_tickets.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <stdexcept>
#include <thread>
// ROCLIC

namespace vimp {
namespace p = protocol;
namespace {
constexpr auto idleWorldRefreshInterval = std::chrono::milliseconds(500);
constexpr auto sessionResumeWindow = std::chrono::seconds(8);
constexpr std::int64_t boardingRadiusMm = 6000;
std::optional<p::ResumeToken> issue_resume_token() {
    p::ResumeToken token{};
    if (RAND_bytes(token.data(), static_cast<int>(token.size())) != 1 ||
        std::ranges::all_of(token, [](auto byte) { return byte == 0; }))
        return std::nullopt;
    return token;
}

bool matches_token(const p::ResumeToken &offered, const p::ResumeToken &stored) {
    return CRYPTO_memcmp(offered.data(), stored.data(), offered.size()) == 0;
}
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
    std::uint8_t fields = 0;
    for (const auto &entity : world)
        fields |= p::fields_for(entity);
    const auto capacity = p::fragment_capacity(fields);
    fragments.reserve(std::max(std::size_t{1}, (world.size() + capacity - 1) / capacity));
    for (std::size_t start = 0;; start += capacity) {
        const auto count = std::min(world.size() - start, capacity);
        const auto entities = world.subspan(start, count);
        fragments.emplace_back(p::WorldFragment{0,
                                                sequence,
                                                static_cast<std::uint8_t>(world.size()),
                                                static_cast<std::uint8_t>(start),
                                                {entities.begin(), entities.end()}, fields});
        if (start + count == world.size())
            return fragments;
    }
}

std::uint64_t project_entities(std::span<p::WorldEntity> world, std::uint64_t capabilities) {
    std::uint64_t projected = 0;
    for (auto &entity : world) {
        if (entity.parent && (!(capabilities & p::attachment_view) ||
            !std::ranges::binary_search(world, entity.parent, {}, world_entity_id))) {
            entity.parent = 0;
            projected |= p::attachment_view;
        }
    }
    if ((capabilities & p::entity_capabilities) == p::entity_capabilities &&
        (capabilities & p::details_view))
        return projected;
    for (auto &entity : world) {
        const auto missing = p::required_entity_capability(entity.kind, entity.state) & ~capabilities;
        const bool hideKind = missing && entity.kind > EntityKind::Vehicle;
        if (entity.animation != Animation{} && (hideKind || !(capabilities & p::animation_capability))) {
            entity.animation = {};
            // Hiding a category does not imply that other actors lose animation support.
            projected |= p::animation_capability & ~capabilities;
        }
        if (entity.status.health != 100 && (hideKind || !(capabilities & p::health_capability))) {
            entity.status.health = 100;
            projected |= p::health_capability & ~capabilities;
        }
        if (entity.status.equipment != Equipment::None &&
            (hideKind || !(capabilities & p::equipment_capability))) {
            entity.status.equipment = Equipment::None;
            projected |= p::equipment_capability & ~capabilities;
        }
        if (entity.vehicle != VehicleState{} && !(capabilities & p::extension_capability)) {
            entity.vehicle = {};
            projected |= p::extension_capability;
        } else if (has_dynamics(entity.vehicle) && !(capabilities & p::dynamics_view)) {
            entity.vehicle = {entity.vehicle.yaw, entity.vehicle.pitch, entity.vehicle.roll};
            projected |= p::dynamics_view;
        } else if (has_vehicle_details(entity.vehicle) && !(capabilities & p::details_view)) {
            entity.vehicle = {entity.vehicle.yaw, entity.vehicle.pitch, entity.vehicle.roll,
                              entity.vehicle.speedCmPerSec};
            projected |= p::details_view;
        }
        if (missing) {
            if (hideKind)
                entity.kind = EntityKind::Object;
            entity.state = EntityState::Idle;
            projected |= missing;
        }
    }
    return projected;
}

struct LegacyWorld {
    p::PositionSnapshot snapshot;
    std::vector<p::CatalogEntity> catalog;
};

std::size_t legacy_wire_bytes(std::size_t entities, bool sendCatalog, std::size_t catalogEntries) {
    const auto snapshotBytes = p::header_size + p::snapshot_header_size + p::snapshot_entity_size * entities;
    const auto catalogBytes = p::header_size + p::catalog_header_size + p::catalog_entity_size * catalogEntries;
    return snapshotBytes + (sendCatalog ? catalogBytes : 0);
}

LegacyWorld legacy_world(std::span<const p::WorldEntity> visible, std::uint64_t sequence) {
    LegacyWorld result{{0, sequence, {}}, {}};
    result.catalog.reserve(visible.size());
    result.snapshot.entities.reserve(visible.size());
    for (const auto &entity : visible) {
        result.snapshot.entities.push_back(entity.position);
        if (entity.kind != EntityKind::Unknown)
            result.catalog.push_back({entity.position.id, entity.kind > EntityKind::Vehicle
                                                              ? EntityKind::Object : entity.kind});
    }
    return result;
}
} // namespace
Server::Server(NetworkRuntime &network, ServerConfig config, std::shared_ptr<spdlog::logger> logger,
               IGameAdapter *world, std::optional<EntityId> vehicle, JoinTickets *tickets)
    : network_(network), config_(std::move(config)), logger_(std::move(logger)), world_(world),
      tickets_(tickets) {
    config_.validate();
    worldClock_.serverUs = clock_microseconds(Clock::now());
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
bool Server::blocked(std::string name) const {
    if (!admission_)
        return false;
    const auto first = name.find_first_not_of(' ');
    if (first == std::string::npos)
        return true;
    name = name.substr(first, name.find_last_not_of(' ') - first + 1);
    for (char &c : name)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c + ('a' - 'A'));
    return admission_->denies(name);
}

bool Server::dismiss(std::uint64_t session) {
    if (session == 0)
        return false;
    for (const auto &[connection, peer] : peers_) {
        if (peer.session == session) {
            drop(connection, p::ErrorCode::AuthenticationFailed, "Removed by operator");
            return true;
        }
    }
    return false;
}

void Server::update_bans(std::shared_ptr<const std::set<std::string>> names) {
    if (!names)
        return update_admission(nullptr);
    auto policy = std::make_shared<AdmissionPolicy>();
    if (admission_) {
        policy->restricted = admission_->restricted;
        policy->allowed = admission_->allowed;
    }
    policy->banned = *names;
    update_admission(std::move(policy));
}

void Server::update_admission(std::shared_ptr<const AdmissionPolicy> policy) {
    if (!policy && !moderationUnavailable_)
        logger_->warn("[AUTH] Moderation unavailable, admission paused");
    moderationUnavailable_ = !policy;
    if (!policy || policy == admission_)
        return;
    admission_ = std::move(policy);
    if (admission_->banned.empty() && !admission_->restricted)
        return;
    std::set<std::uint64_t> denied;
    for (const auto &session : sessions_)
        if (blocked(session.name))
            denied.insert(session.id);
    if (denied.empty())
        return;
    for (auto it = peers_.begin(); it != peers_.end();) {
        const auto &entry = *it++;
        if (denied.contains(entry.second.session))
            drop(entry.first, p::ErrorCode::AuthenticationFailed, "Access suspended");
    }
    for (auto &[id, saved] : suspended_)
        if (denied.contains(id))
            saved.expiry = Clock::time_point{};
    expire_suspended(Clock::now());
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
        suspend_or_close(connection, "Transport closed", false);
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
        if (it->second.session)
            retire_session(it->second.session, reason);
        peers_.erase(it);
    }
    close_transport(connection, reason, linger, reasonCode);
}

void Server::retire_session(std::uint64_t id, const char *reason) {
    // Resuming preserves the original position in the sorted roster.
    const auto session = std::ranges::lower_bound(sessions_, id, {}, &PlayerSession::id);
    record_player_change(PlayerChangeKind::Left, std::move(*session));
    sessions_.erase(session);
    ++stats_.disconnections;
    logger_->info("[PLAYER] Client {} disconnected: {}", id, reason);
}

void Server::close_transport(HSteamNetConnection connection, const char *reason, bool linger,
                             int reasonCode) {
    network_.sockets().SetConnectionUserData(connection, -1);
    network_.sockets().CloseConnection(connection, reasonCode, reason, linger);
}

void Server::suspend_or_close(HSteamNetConnection connection, const char *reason, bool linger,
                              int reasonCode) {
    const auto found = peers_.find(connection);
    if (found == peers_.end() || !found->second.resumeToken || stopping_) {
        close(connection, reason, linger, reasonCode);
        return;
    }
    auto &peer = found->second;
    if (peer.player) {
        peer.player->pending.clear();
        if (auto *seat = find_seat(*peer.player))
            seat->connection = k_HSteamNetConnection_Invalid;
    }
    suspended_.emplace(peer.session, SuspendedSession{peer.capabilities, std::move(peer.player),
                        *peer.resumeToken, peer.previousResumeToken, peer.resourceInput,
                        peer.resourceOutput, peer.voicePermissions, peer.voiceChannel,
                        peer.voiceInput, peer.voiceOutput, peer.voiceSequence,
                        Clock::now() + sessionResumeWindow});
    logger_->info("[PLAYER] Session {} waiting for reconnect", peer.session);
    peers_.erase(found);
    close_transport(connection, reason, linger, reasonCode);
}

void Server::expire_suspended(Clock::time_point now) {
    for (auto it = suspended_.begin(); it != suspended_.end();) {
        const auto &saved = it->second.player;
        const bool missing = saved && ((saved->vehicle && !world_->position(saved->vehicle)) ||
                                       (saved->character && !world_->position(saved->character)));
        if (!missing && it->second.expiry > now) {
            ++it;
            continue;
        }
        if (const auto &player = it->second.player) {
            if (auto *seat = find_seat(*player); seat && seat->session == it->first)
                *seat = {};
            if (player->character)
                world_->despawn_entity(player->character);
        }
        retire_session(it->first, missing ? "Reserved entity retired" : "Reconnect window ended");
        it = suspended_.erase(it);
    }
}
void Server::drop(HSteamNetConnection connection, p::ErrorCode code, const char *reason) {
    logger_->debug("[NET] Closing connection {} with VIMP code {} ({})", connection,
                   static_cast<unsigned>(code), reason);
    network_.send(connection, p::Error{code, reason});
    network_.sockets().FlushMessagesOnConnection(connection);
    close(connection, reason, true, 1000 + static_cast<int>(code));
}

void Server::resume(HSteamNetConnection connection, Peer &peer, const p::ClientResume &request,
                    Clock::time_point now) {
    const auto found = suspended_.find(request.session);
    if (found == suspended_.end() &&
        std::ranges::binary_search(sessions_, request.session, {}, &PlayerSession::id)) {
        const auto active = std::ranges::find_if(peers_, [&](const auto &entry) {
            const auto &owner = entry.second;
            return owner.session == request.session && owner.resumeToken &&
                   (matches_token(request.token, *owner.resumeToken) ||
                    (owner.previousResumeToken && matches_token(request.token, *owner.previousResumeToken)));
        });
        if (active != peers_.end()) {
            drop(connection, p::ErrorCode::ResumePending, "Session transport is still active");
            return;
        }
    }
    if (moderationUnavailable_ || found == suspended_.end() || now >= found->second.expiry ||
        (!matches_token(request.token, found->second.token) &&
         (!found->second.previousToken || !matches_token(request.token, *found->second.previousToken)))) {
        ++stats_.handshakeRejected;
        drop(connection, p::ErrorCode::ResumeUnavailable, "Session cannot be resumed");
        return;
    }
    auto &saved = found->second;
    const auto token = issue_resume_token();
    if (!token || ((saved.capabilities & p::fragmented_world_capability) &&
                   !network_.prioritize_control(connection))) {
        drop(connection, p::ErrorCode::InternalError, "Cannot prepare the replacement transport");
        return;
    }

    std::optional<p::ResumePlayerState> state;
    Seat *seat = nullptr;
    if (auto &player = saved.player) {
        const auto position = world_->position(player->vehicle ? player->vehicle : player->character);
        const auto point = position ? quantize_position(*position) : std::nullopt;
        seat = find_seat(*player);
        if (!point || (player->vehicle && (!seat || seat->session != request.session)) ||
            (player->character && player->vehicle && !world_->update_entity(player->character, *position))) {
            drop(connection, p::ErrorCode::ResumeUnavailable, "Session state is unavailable");
            return;
        }
        player->position = *point;
        player->lastReceived = player->acknowledged = 0;
        player->nextMove = now;
        state = p::ResumePlayerState{player->controlled_entity(), player->vehicle, player->seat, *point};
    }
    if (!network_.send(connection, p::ServerWelcome{request.session, request.nonce,
                        config_.heartbeatIntervalMs, config_.clientTimeoutMs,
                        saved.capabilities, token, state})) {
        close(connection, "Resume welcome send failed", false);
        return;
    }
    if (seat)
        seat->connection = connection;
    peer.session = request.session;
    peer.capabilities = saved.capabilities;
    peer.player = std::move(saved.player);
    peer.resourceInput = saved.resourceInput;
    peer.voicePermissions = saved.voicePermissions;
    peer.voiceChannel = saved.voiceChannel;
    peer.voiceInput = saved.voiceInput;
    peer.voiceOutput = saved.voiceOutput;
    peer.voiceSequence = saved.voiceSequence;
    peer.resourceOutput = saved.resourceOutput;
    peer.resumeToken = token;
    // Keep the presented credential until the replacement client confirms receipt of welcome.
    peer.previousResumeToken = request.token;
    peer.lastActivity = peer.lastPing = now;
    suspended_.erase(found);
    logger_->info("[PLAYER] Session {} resumed", peer.session);
}

std::size_t Server::publish_world_event(EntityId source, std::string_view topic,
                                        const ResourceSetting &value) {
    if (!running() || !world_ || !valid_resource_name(topic) || !valid_resource_event_value(value) ||
        (source && !world_->position(source)))
        return 0;
    p::WorldEvent event{0, source, std::string(topic), value};
    const auto now = Clock::now();
    std::size_t delivered = 0;
    for (auto &[connection, peer] : peers_) {
        if (!(peer.extensions.value_or(0) & p::world_events_extension) ||
            (source && !view_contains(peer, source)))
            continue;
        event.session = peer.session;
        if (peer.actionOutput.allow(p::max_packet_size, now) && network_.send(connection, event))
            ++delivered;
    }
    return delivered;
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

std::set<std::uint64_t> Server::private_voice_members(std::uint16_t id) const {
    const voice::Channel room{voice::Route::Private, id};
    std::set<std::uint64_t> members;
    for (const auto &[connection, peer] : peers_)
        if (peer.session && peer.voiceChannel == room)
            members.insert(peer.session);
    for (const auto &[session, saved] : suspended_)
        if (saved.voiceChannel == room)
            members.insert(session);
    return members;
}

bool Server::set_private_voice_room(std::uint16_t id, std::span<const std::uint64_t> members) {
    const voice::Channel room{voice::Route::Private, id};
    if (!id || members.size() > config_.maxPlayers ||
        (!managedVoiceRooms_.contains(id) && managedVoiceRooms_.size() >= config_.maxPlayers))
        return false;
    const std::set<std::uint64_t> requested(members.begin(), members.end());
    if (requested.contains(0) || requested.size() != members.size())
        return false;
    // Validate the entire roster before changing live or reconnecting sessions.
    std::size_t found = 0;
    for (const auto &[connection, peer] : peers_) {
        if (!requested.contains(peer.session))
            continue;
        if (!(peer.extensions.value_or(0) & p::voice_extension))
            return false;
        ++found;
    }
    for (const auto &[session, saved] : suspended_)
        if (saved.voiceChannel == room && requested.contains(session))
            ++found;
    if (found != requested.size())
        return false;

    managedVoiceRooms_.insert(id);
    for (auto &[connection, peer] : peers_) {
        if (requested.contains(peer.session))
            peer.voiceChannel = room;
        else if (peer.voiceChannel == room)
            peer.voiceChannel = {};
    }
    for (auto &[session, saved] : suspended_)
        if (saved.voiceChannel == room && !requested.contains(session))
            saved.voiceChannel = {};
    return true;
}

bool Server::release_private_voice_room(std::uint16_t id) {
    if (!managedVoiceRooms_.contains(id) || !set_private_voice_room(id, {}))
        return false;
    managedVoiceRooms_.erase(id);
    return true;
}

bool Server::set_voice_channel(std::uint64_t session, voice::Channel channel) {
    if (!session || !channel.valid() ||
        (channel.route == voice::Route::Private && managedVoiceRooms_.contains(channel.id)))
        return false;
    for (auto &[connection, peer] : peers_) {
        if (peer.session == session && (peer.extensions.value_or(0) & p::voice_extension)) {
            if (peer.voiceChannel.route == voice::Route::Private &&
                managedVoiceRooms_.contains(peer.voiceChannel.id))
                return false;
            peer.voiceChannel = channel;
            return true;
        }
    }
    return false;
}

bool Server::set_voice_permissions(std::uint64_t session, voice::Permissions permissions) {
    for (auto &[connection, peer] : peers_) {
        if (session && peer.session == session && (peer.extensions.value_or(0) & p::voice_extension)) {
            peer.voicePermissions = permissions;
            return true;
        }
    }
    return false;
}

bool Server::manage_voice_channel(std::uint64_t actor, std::uint64_t target, voice::Channel channel) {
    for (const auto &[connection, peer] : peers_) {
        if (actor && actor == peer.session && peer.voicePermissions.admin &&
            (peer.extensions.value_or(0) & p::voice_extension))
            return set_voice_channel(target, channel);
    }
    return false;
}

void Server::enable_voice(double radius) {
    if (!std::isfinite(radius) || radius <= 0 || radius > 1000)
        throw std::invalid_argument("Voice radius out of range");
    voiceRadius_ = radius;
}

void Server::relay_voice(Peer &source, std::span<const std::uint8_t> bytes, Clock::time_point now) {
    if (!source.voiceInput.allow(bytes.size(), now) || !voiceBudget_) {
        ++stats_.voiceLimited;
        return;
    }
    const auto frame = voice::decode(bytes);
    if (!world_ || !source.player || !source.voicePermissions.transmit || !frame ||
        frame->sender != source.session || frame->sequence <= source.voiceSequence ||
        (frame->channel.route != voice::Route::Nearby && source.voiceChannel != frame->channel)) {
        ++stats_.voiceRejected;
        return;
    }
    const auto nearby = frame->channel.route == voice::Route::Nearby;
    source.voiceSequence = frame->sequence;
    const auto origin = world_->position(source.player->controlled_entity());
    if (!origin)
        return;
    for (auto &[connection, target] : peers_) {
        if (&target == &source || !target.voicePermissions.listen || !target.player || !(target.extensions.value_or(0) & p::voice_extension))
            continue;
        const auto pos = world_->position(target.player->controlled_entity());
        const bool audible = nearby
            ? pos && std::hypot(pos->x - origin->x, pos->y - origin->y, pos->z - origin->z) <= voiceRadius_
            : target.voiceChannel == frame->channel;
        if (!audible)
            continue;
        if (!voiceBudget_) {
            ++stats_.voiceLimited;
            break;
        }
        if (!target.voiceOutput.allow(bytes.size(), now)) {
            ++stats_.voiceSkipped;
            continue;
        }
        --voiceBudget_;
        if (network_.send_lane(connection, bytes, voice::lane))
            ++stats_.voiceSent;
        else
            ++stats_.voiceSkipped;
    }
}

void Server::handle(HSteamNetConnection connection, const SteamNetworkingMessage_t &message) {
    auto it = peers_.find(connection);
    if (it == peers_.end())
        return;
    auto &peer = it->second;
    const auto now = Clock::now();
    if (message.m_idxLane == voice::lane && message.m_cbSize >= 0 && peer.session &&
        (peer.extensions.value_or(0) & p::voice_extension)) {
        relay_voice(peer, {static_cast<const std::uint8_t *>(message.m_pData),
                           static_cast<std::size_t>(message.m_cbSize)}, now);
        return;
    }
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
        if (const auto *request = std::get_if<p::ClientResume>(&*decoded)) {
            resume(connection, peer, *request, now);
            return;
        }
        auto *hello = std::get_if<p::ClientHello>(&*decoded);
        if (!hello) {
            ++stats_.invalidPackets;
            drop(connection, p::ErrorCode::UnexpectedMessage, "Expected CLIENT_HELLO");
            return;
        }
        auto supported = world_ ? p::world_capabilities | p::compressed_world_capability |
                                      p::world_delta_capability | p::entity_capabilities |
                                      p::actor_action_capability | p::scene_capabilities
                                : p::base_capabilities;
        supported |= p::resume_session_capability | p::clock_sync_capability;
        if (world_ && (hello->requestedCapabilities & p::fragmented_world_capability))
            supported |= p::extension_capability;
        if (world_ && propHandler_)
            supported |= p::interaction_capability;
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
        if (sessions_.size() >= config_.maxPlayers) {
            drop(connection, p::ErrorCode::ServerFull, "Server full");
            return;
        }
        if (nextSession_ == std::numeric_limits<std::uint64_t>::max()) {
            drop(connection, p::ErrorCode::InternalError, "Session identifiers exhausted");
            return;
        }
        std::uint32_t accountId = 0;
        if (tickets_ && (moderationUnavailable_ || blocked(hello->name) ||
                         !tickets_->accept(hello->name, hello->joinTicket, accountId) ||
                         (accountId && std::ranges::find(sessions_, accountId, &PlayerSession::accountId)
                                           != sessions_.end()))) {
            ++stats_.handshakeRejected;
            drop(connection, p::ErrorCode::AuthenticationFailed, "A valid invitation is required");
            return;
        }
        if ((capabilities & p::fragmented_world_capability) &&
            !network_.prioritize_control(connection)) {
            drop(connection, p::ErrorCode::InternalError, "Cannot configure snapshot priority");
            return;
        }
        const auto token = (capabilities & p::resume_session_capability) ? issue_resume_token()
                                                                          : std::nullopt;
        if ((capabilities & p::resume_session_capability) && !token) {
            drop(connection, p::ErrorCode::InternalError, "Cannot issue a resume credential");
            return;
        }
        if (capabilities & p::vehicle_control_capability) {
            for (auto &car : vehicles_) {
                if (!car.occupants[p::driver_seat].available())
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
                car.used = true;
                car.emptySince.reset();
                car.occupants[p::driver_seat] = {nextSession_, connection};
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
                                            config_.clientTimeoutMs, capabilities, token})) {
            close(connection, "Welcome send failed", false);
            return;
        }
        if (peer.player &&
            !network_.send(connection, p::PlayerAssigned{session, peer.player->controlled_entity(),
                                                         peer.player->position})) {
            close(connection, "Player assignment send failed", false);
            return;
        }
        sessions_.push_back({session, std::move(hello->name), {}, accountId});
        record_player_change(PlayerChangeKind::Joined, sessions_.back());
        peer.session = session;
        peer.capabilities = capabilities;
        peer.resumeToken = token;
        peer.lastActivity = now;
        peer.lastPing = now;
        ++stats_.sessions;
        logger_->info("[PLAYER] Client {} connected", session);
        if (tickets_)
            logger_->info("[AUTH] Session {} verified for {}", session, sessions_.back().name);
        return;
    }
    if (const auto *ping = std::get_if<p::Ping>(&*decoded); ping && ping->session == peer.session) {
        if (!peer.pings.accept_request(ping->sequence))
            return;
        peer.previousResumeToken.reset();
        p::Pong reply{peer.session, ping->sequence};
        if (peer.capabilities & p::clock_sync_capability)
            reply.clock = p::PongStamps{clock_microseconds(now), clock_microseconds(Clock::now())};
        if (network_.send_heartbeat(connection, reply) == HeartbeatSend::Failed) {
            suspend_or_close(connection, "Pong send failed", false);
            return;
        }
        peer.lastActivity = now;
    } else if (const auto *pong = std::get_if<p::Pong>(&*decoded);
               pong && pong->session == peer.session && !pong->clock) {
        if (const auto rtt = peer.pings.acknowledge(
                pong->sequence, now, std::chrono::milliseconds(config_.clientTimeoutMs))) {
            peer.previousResumeToken.reset();
            peer.lastActivity = now;
            lastRttMs_ = *rtt;
            auto session = std::ranges::lower_bound(sessions_, peer.session, {}, &PlayerSession::id);
            if (session != sessions_.end() && session->id == peer.session)
                session->pingMs = *rtt;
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
    } else if (const auto *extensions = std::get_if<p::Extensions>(&*decoded);
               extensions && extensions->session == peer.session && !peer.extensions &&
               (peer.capabilities & p::extension_capability)) {
        peer.extensions = p::negotiated_extensions(extensions->mask);
        if (voiceRadius_ <= 0 || !peer.player || !(peer.capabilities & p::fragmented_world_capability))
            *peer.extensions &= ~p::voice_extension;
        if ((*peer.extensions & p::vehicle_state_extension) &&
            std::ranges::any_of(lastWorld_, [](const auto &item) { return item.vehicle != VehicleState{}; }))
            peer.worldRevisionSent = 0;
        if ((*peer.extensions & p::attachment_extension) &&
            std::ranges::any_of(lastWorld_, [](const auto &item) { return item.parent != 0; }))
            peer.worldRevisionSent = 0;
        if (!network_.send(connection, p::Extensions{peer.session, *peer.extensions}))
            close(connection, "Extension reply failed", false);
        else
            logger_->info("[NET] Negotiated extensions={} compression={}", *peer.extensions,
                          (peer.capabilities & p::compressed_world_capability) != 0);
    } else if (const auto *prop = std::get_if<p::PropRequest>(&*decoded);
               prop && prop->session == peer.session && (peer.capabilities & p::interaction_capability)) {
        handle_prop(peer, *prop, now);
    } else if (const auto *request = std::get_if<p::ActionRequest>(&*decoded);
               request && request->session == peer.session &&
               (peer.capabilities & p::actor_action_capability)) {
        if (!peer.player || !peer.player->character || peer.player->vehicle ||
            !peer.actionInput.allow(static_cast<std::size_t>(message.m_cbSize), now) ||
            !world_->position(peer.player->character)) {
            ++stats_.actionsRejected;
            return;
        }
        ++stats_.actionsAccepted;
        publish_action(peer.player->character, request->action, now);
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
bool Server::view_contains(const Peer &peer, EntityId id) const {
    const auto &visible = interest_ ? peer.interestWorld : lastWorld_;
    return peer.worldRevisionSent && (!interest_ || peer.interestSent) &&
           std::ranges::binary_search(visible, id, {}, world_entity_id);
}

void Server::handle_prop(Peer &peer, const p::PropRequest &request, Clock::time_point now) {
    const auto actor = peer.player ? peer.player->character : 0;
    if (!actor || peer.player->vehicle || actor == request.target || !propHandler_ ||
        !peer.actionInput.allow(p::max_packet_size, now) || !view_contains(peer, request.target) ||
        !propHandler_(actor, request.target, request.open)) {
        ++stats_.interactionsRejected;
        return;
    }
    ++stats_.interactionsAccepted;
    for (auto &[connection, viewer] : peers_) {
        if (!(viewer.capabilities & p::interaction_capability) || !view_contains(viewer, actor) ||
            !view_contains(viewer, request.target))
            continue;
        if (!viewer.actionOutput.allow(p::max_packet_size, now) ||
            !network_.send(connection, p::PropInteraction{viewer.session, actor, request.target, request.open}))
            ++stats_.interactionsSkipped;
    }
}

void Server::publish_action(EntityId actor, p::ActionKind action, Clock::time_point now) {
    for (auto &[connection, peer] : peers_) {
        if (!peer.session || !(peer.capabilities & p::actor_action_capability))
            continue;
        if (!view_contains(peer, actor))
            continue;
        if (peer.actionSequence == std::numeric_limits<std::uint64_t>::max() ||
            !peer.actionOutput.allow(p::max_packet_size, now) ||
            !network_.send(connection, p::ActorAction{peer.session, peer.actionSequence + 1, actor, action})) {
            ++stats_.actionsSkipped;
            continue;
        }
        ++peer.actionSequence;
        ++stats_.actionsSent;
    }
}

Server::Seat *Server::find_seat(const Player &player) {
    if (!player.vehicle)
        return nullptr;
    auto car = std::ranges::find(vehicles_, player.vehicle, &Vehicle::entity);
    return car != vehicles_.end() ? &car->occupants[player.seat] : nullptr;
}

void Server::release_seat(const Player &player, HSteamNetConnection connection) {
    if (auto *seat = find_seat(player); seat && seat->connection == connection)
        *seat = {};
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
        player.walkingUntil = {};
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
        const auto free = std::find_if(begin, end, [](const auto &seat) { return seat.available(); });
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
    chosen->used = true;
    chosen->emptySince.reset();
    chosen->occupants[chosenSeat] = {peers_.at(connection).session, connection};
    player.vehicle = chosen->entity;
    player.seat = chosenSeat;
    player.position = chosenPosition;
    return Status::Applied;
}

void Server::update_seated_characters(Clock::time_point now) {
    bool retired = false;
    for (auto &car : vehicles_) {
        const auto position = world_->position(car.entity);
        if (!position) {
            retired = true;
            // A legacy driver may have no separate avatar. Retire all live owners.
            for (const auto seat : car.occupants)
                if (seat.connection != k_HSteamNetConnection_Invalid)
                    drop(seat.connection, p::ErrorCode::InternalError, "Vehicle retired");
            continue;
        }
        if (std::ranges::all_of(car.occupants, &Seat::available)) {
            if (config_.abandonedVehicleMs && car.used) {
                if (!car.emptySince)
                    car.emptySince = now;
                if (now - *car.emptySince >= std::chrono::milliseconds(config_.abandonedVehicleMs) &&
                    world_->despawn_entity(car.entity))
                    retired = true;
            }
            continue;
        }
        car.used = true;
        car.emptySince.reset();
        const auto point = position ? quantize_position(*position) : std::nullopt;
        for (const auto &seat : car.occupants) {
            if (seat.available())
                continue;
            if (seat.connection == k_HSteamNetConnection_Invalid) {
                const auto parked = suspended_.find(seat.session);
                if (point && parked != suspended_.end() && parked->second.player &&
                    parked->second.player->character &&
                    world_->update_entity(parked->second.player->character, *position))
                    parked->second.player->position = *point;
                continue;
            }
            const auto connection = seat.connection;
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
    if (retired)
        std::erase_if(vehicles_, [&](const Vehicle &car) { return !world_->position(car.entity); });
}

bool Server::process_movement(HSteamNetConnection connection, Peer &peer, Clock::time_point now) {
    auto &player = *peer.player;
    if (!player.vehicle && !world_->position(player.character))
        return false;
    if (player.passenger() || now < player.nextMove)
        return true;
    if (player.pending.empty()) {
        player.nextMove = now;
        return true;
    }
    // Resolve the target from the session and recheck the seat when consuming queued input.
    if (player.driving()) {
        const auto *seat = find_seat(player);
        if (!seat || seat->connection != connection || seat->session != peer.session)
            return false;
    } else if (!player.character || player.vehicle) {
        return false;
    }
    // The server clock determines the amount of movement, even if inputs arrive in a burst.
    player.nextMove = std::max(now, player.nextMove + movement_interval);
    const auto command = player.pending.front();
    const auto position = advance_position(player.position, command.direction,
                                           player.driving() ? MoveMode::Drive : MoveMode::Walk);
    if (player.driving()) {
        if (const auto state = world_->vehicle_state(player.vehicle); state && !state->engineOn) {
            // Reconcile predicted input against the unchanged authoritative position.
            player.pending.pop_front();
            player.acknowledged = command.sequence;
            return true;
        }
        // The four ordered directions start at north and turn clockwise.
        const auto yaw = static_cast<std::uint16_t>((static_cast<int>(command.direction) - 1) * 9000);
        if (!world_->drive_vehicle(player.vehicle, world_units(position), yaw))
            return false;
    } else if (!world_->update_entity(player.character, world_units(position))) {
        return false;
    }
    player.pending.pop_front();
    if (!player.vehicle && position != player.position) {
        // Keep a single accepted step visible through at least one snapshot interval.
        const auto interval = std::chrono::milliseconds((1000U + config_.snapshotRateHz - 1) /
                                                        config_.snapshotRateHz);
        player.walkingUntil = now + std::max(5 * movement_interval, 2 * interval);
    }
    player.position = position;
    player.acknowledged = command.sequence;
    return true;
}
bool Server::set_world_clock(std::uint32_t dayMs, unsigned rate) {
    if (!world_ || dayMs >= p::day_ms || rate > 60 ||
        worldClock_.revision == std::numeric_limits<std::uint64_t>::max())
        return false;
    worldClock_ = {0, worldClock_.revision + 1, clock_microseconds(Clock::now()), dayMs,
                   static_cast<std::uint8_t>(rate)};
    return true;
}

std::uint32_t Server::world_millis(Clock::time_point now) const {
    return p::world_millis_at(worldClock_, clock_microseconds(now));
}

bool Server::set_driver_light(std::uint64_t session, EntityId vehicle, unsigned index, bool enabled) {
    if (!world_ || !session || !vehicle || index >= 4)
        return false;
    const auto car = std::ranges::find(vehicles_, vehicle, &Vehicle::entity);
    if (car == vehicles_.end())
        return false;
    const auto &seat = car->occupants[p::driver_seat];
    return seat.session == session && seat.connection != k_HSteamNetConnection_Invalid &&
           world_->set_light(vehicle, index, enabled);
}

bool Server::set_weather(p::Weather value) {
    if (!world_ || !p::valid_weather(value))
        return false;
    if (weather_ == value)
        return true;
    if (weatherRevision_ == std::numeric_limits<std::uint64_t>::max())
        return false;
    weather_ = value;
    ++weatherRevision_;
    return true;
}

bool Server::set_environment(p::Environment value) {
    if (!world_ || !p::valid_environment(value))
        return false;
    if (environment_ == value)
        return true;
    if (environmentRevision_ == std::numeric_limits<std::uint64_t>::max())
        return false;
    environment_ = value;
    ++environmentRevision_;
    return true;
}

void Server::broadcast_positions(Clock::time_point now) {
    if (!world_ || now < nextSnapshot_)
        return;
    for (auto &[connection, peer] : peers_) {
        if ((peer.capabilities & p::world_clock_capability) && peer.clockSent != worldClock_.revision) {
            auto update = worldClock_;
            update.session = peer.session;
            if (network_.send(connection, update))
                peer.clockSent = update.revision;
        }
        if ((peer.capabilities & p::weather_capability) && peer.weatherSent != weatherRevision_ &&
            network_.send(connection, p::WeatherUpdate{peer.session, weatherRevision_, weather_}))
            peer.weatherSent = weatherRevision_;
        if ((peer.capabilities & p::environment_capability) && peer.environmentSent != environmentRevision_ &&
            network_.send(connection, p::EnvironmentUpdate{peer.session, environmentRevision_, environment_}))
            peer.environmentSent = environmentRevision_;
    }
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
    for (const auto &entry : peers_) {
        const auto &player = entry.second.player;
        if (!player || !player->character)
            continue;
        const auto state = player->locomotion(now);
        if (state == EntityState::Idle)
            continue;
        const auto found = std::ranges::lower_bound(*world, player->character, {}, world_entity_id);
        if (found != world->end() && found->position.id == player->character &&
            found->kind == EntityKind::Player)
            found->state = state;
    }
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
        broadcast_legacy_world(now, sequence);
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

    std::uint64_t present = 0;
    for (const auto &entity : lastWorld_) {
        if (entity.parent)
            present |= p::attachment_view;
        present |= p::required_entity_capability(entity.kind, entity.state);
        if (entity.animation != Animation{})
            present |= p::animation_capability;
        if (entity.status.health != 100)
            present |= p::health_capability;
        if (entity.status.equipment != Equipment::None)
            present |= p::equipment_capability;
        if (entity.vehicle != VehicleState{})
            present |= p::extension_capability;
        if (has_dynamics(entity.vehicle))
            present |= p::dynamics_view;
        if (has_vehicle_details(entity.vehicle))
            present |= p::details_view;
    }
    struct Variant {
        std::vector<p::WorldEntity> projected;
        std::vector<p::PreparedWorldFragment> fragments;
    };
    Variant original;
    std::map<std::uint64_t, Variant> variants;
    for (auto &entry : peers_) {
        if (!due(entry))
            continue;
        auto &[connection, peer] = entry;
        const auto caps = p::view_capabilities(peer.capabilities, peer.extensions.value_or(0));
        const auto missing = present & ~caps;
        auto &[projected, fragments] = missing ? variants[missing] : original;
        if (missing && projected.empty()) {
            projected = lastWorld_;
            project_entities(projected, caps);
        }
        const auto &visible = missing ? projected : lastWorld_;
        if (fragments.empty()) {
            const auto beginEncode = Clock::now();
            fragments = prepare_fragments(visible, sequence);
            stats_.serializationNs += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - beginEncode).count());
            stats_.worldFragmentsEncoded += fragments.size();
        }
        send_world_view(connection, peer, visible, fragments, now, sequence);
    }
}
bool Server::send_world_view(HSteamNetConnection connection, Peer &peer,
                             std::span<const p::WorldEntity> visible,
                             std::span<p::PreparedWorldFragment> fragments,
                             Clock::time_point now, std::uint64_t sequence) {
    constexpr auto capacity = p::fragment_capacity(p::known_fields);
    constexpr auto fullFragments = (p::max_world_entities + capacity - 1) / capacity;
    static_assert(fullFragments * (p::header_size + p::world_fragment_header_size) +
                      p::max_world_entities * (p::world_entity_size + p::field_bytes(p::known_fields)) <= 2 * min_world_budget);
    const bool compress = (peer.capabilities & p::compressed_world_capability) != 0;
    std::optional<std::size_t> fullSize;
    const auto measureFull = [&] {
        if (!fullSize) {
            fullSize = 0;
            for (auto &fragment : fragments)
                *fullSize += fragment.for_session(peer.session, compress).size();
        }
        return *fullSize;
    };
    if (peer.worldBaseline && now < peer.nextWorldRefresh) {
        if (auto delta = make_world_delta(peer.session, sequence, *peer.worldBaseline, visible)) {
            const auto bytes = p::encode(p::Packet{std::move(*delta)});
            const auto fullBytes = measureFull();
            if (bytes.size() < fullBytes) {
                if (!reserve_world_bytes(peer, bytes.size(), now))
                    return false;
                if (!network_.send_world(connection, bytes)) {
                    ++stats_.worldTransportDeferred;
                    return false;
                }
                ++stats_.worldDeltasSent;
                stats_.worldDeltaBytes += bytes.size();
                stats_.worldDeltaFullBytes += fullBytes;
                peer.worldRevisionSent = worldRevision_;
                return true;
            }
        }
    }
    if (peer.worldBudget && !reserve_world_bytes(peer, measureFull(), now))
        return false;
    for (auto &fragment : fragments) {
        if (!network_.send_world_fragment(connection, fragment, peer.session, compress)) {
            ++stats_.worldTransportDeferred;
            return false;
        }
        ++stats_.worldFragmentsSent;
        const auto wire = fragment.size(compress);
        stats_.worldFragmentBytes += wire;
        if (wire < fragment.size()) {
            ++stats_.worldCompressedFragments;
            stats_.worldFragmentSavings += fragment.size() - wire;
        }
    }
    if (peer.capabilities & p::world_delta_capability) {
        if (!peer.worldBaseline)
            peer.worldBaseline = std::make_unique<WorldBaseline>();
        peer.worldBaseline->sequence = sequence;
        peer.worldBaseline->entities.assign(visible.begin(), visible.end());
    }
    peer.worldRevisionSent = worldRevision_;
    peer.nextWorldRefresh = now + idleWorldRefreshInterval;
    return true;
}

bool Server::reserve_world_bytes(Peer &peer, std::size_t bytes, Clock::time_point now) {
    if (!peer.worldBudget)
        return true;
    if (!peer.worldBudget->reserve(bytes, now)) {
        ++stats_.worldBudgetDeferred;
        return false;
    }
    stats_.worldBudgetReservedBytes += bytes;
    return true;
}

void Server::broadcast_interest_world(Clock::time_point now, std::uint64_t sequence) {
    // Equal IDs can carry different metadata for clients with different capabilities.
    using Views = std::map<std::vector<EntityId>, std::vector<p::PreparedWorldFragment>>;
    std::map<std::uint64_t, Views> encodedViews;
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
            const auto caps = p::view_capabilities(peer.capabilities, peer.extensions.value_or(0));
            const auto projected = project_entities(visible, caps);
            if (maySkip && visible == peer.interestWorld) {
                peer.worldRevisionSent = worldRevision_;
                continue;
            }
            ids.clear();
            for (const auto &entity : visible)
                ids.push_back(entity.position.id);
            const auto [view, added] = encodedViews[projected].try_emplace(ids);
            if (added) {
                const auto beginEncode = Clock::now();
                view->second = prepare_fragments(visible, sequence);
                stats_.serializationNs += static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - beginEncode).count());
                stats_.worldFragmentsEncoded += view->second.size();
            }
            if (!send_world_view(connection, peer, visible, view->second, now, sequence))
                continue;
            peer.interestSent = true;
        } else if (!send_legacy_view(connection, peer, visible, now, sequence)) {
            continue;
        }
        peer.interestWorld = std::move(visible);
    }
}

bool Server::send_legacy_view(HSteamNetConnection connection, Peer &peer,
                              std::span<const p::WorldEntity> visible, Clock::time_point now,
                              std::uint64_t sequence) {
    auto legacy = legacy_world(visible, sequence);
    const bool sendCatalog =
        (peer.capabilities & p::world_catalog_capability) && legacy.catalog != peer.interestCatalog;
    if (!reserve_world_bytes(peer, legacy_wire_bytes(visible.size(), sendCatalog, legacy.catalog.size()), now))
        return false;
    if (sendCatalog) {
        if (!network_.send(connection, p::WorldCatalog{peer.session, legacy.catalog}))
            return false;
        peer.interestCatalog = std::move(legacy.catalog);
    }
    legacy.snapshot.session = peer.session;
    return network_.send(connection, legacy.snapshot);
}

void Server::broadcast_legacy_world(Clock::time_point now, std::uint64_t sequence) {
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
            send_legacy_view(connection, peer, view, now, sequence);
            continue;
        }
        snapshot.session = peer.session;
        const bool sendCatalog =
            (peer.capabilities & p::world_catalog_capability) && peer.catalogSent != catalogRevision_;
        if (!reserve_world_bytes(peer, legacy_wire_bytes(legacySize, sendCatalog, catalog_.size()), now))
            continue;
        if (sendCatalog &&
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
    voiceBudget_ = 512;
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
    expire_suspended(now);
    std::vector<std::pair<HSteamNetConnection, p::ErrorCode>> expired;
    for (auto &[connection, peer] : peers_) {
        if (!peer.session) {
            if (now - peer.connected >= std::chrono::milliseconds(config_.handshakeTimeoutMs))
                expired.emplace_back(connection, p::ErrorCode::HandshakeTimeout);
        } else if (now - peer.lastActivity >= std::chrono::milliseconds(config_.clientTimeoutMs)) {
            expired.emplace_back(connection, p::ErrorCode::Timeout);
        } else if (peer.player && !process_movement(connection, peer, now)) {
            expired.emplace_back(connection, p::ErrorCode::InternalError);
        } else if (now - peer.lastPing >= std::chrono::milliseconds(config_.heartbeatIntervalMs)) {
            // Keep a bounded history so delayed replies survive subsequent heartbeat sends.
            const auto sequence = peer.pings.issue(now);
            peer.lastPing = now;
            const auto result = network_.send_heartbeat(connection, p::Ping{peer.session, sequence});
            if (result != HeartbeatSend::Queued)
                peer.pings.discard_last();
            if (result == HeartbeatSend::Failed)
                expired.emplace_back(connection, p::ErrorCode::InternalError);
        }
    }
    for (const auto &[connection, code] : expired) {
        if (code != p::ErrorCode::InternalError)
            ++stats_.timeouts;
        if (code == p::ErrorCode::Timeout) {
            network_.send(connection, p::Error{code, "Heartbeat timeout"});
            network_.sockets().FlushMessagesOnConnection(connection);
            suspend_or_close(connection, "Heartbeat timeout", true, 1000 + static_cast<int>(code));
            continue;
        }
        drop(connection, code,
             code == p::ErrorCode::HandshakeTimeout ? "Handshake timeout"
             : code == p::ErrorCode::Timeout        ? "Heartbeat timeout"
                                                    : "Session update failed");
    }
    update_seated_characters(now);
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
    managedVoiceRooms_.clear();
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
    expire_suspended(Clock::time_point::max());
    network_.sockets().CloseListenSocket(listener_);
    listener_ = k_HSteamListenSocket_Invalid;
    network_.sockets().DestroyPollGroup(pollGroup_);
    pollGroup_ = k_HSteamNetPollGroup_Invalid;
    network_.pump();
    logger_->info("[SERVER] Stopped cleanly");
}
} // namespace vimp
// ROCLIC
