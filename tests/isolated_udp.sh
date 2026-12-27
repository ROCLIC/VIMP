#!/usr/bin/env bash
# ROCLIC
# Linux CI integration. Two private network namespaces with no external route.
set -euo pipefail
bin=$(realpath "${1:?pass the VIMP binary directory}")
out=$(mktemp -d)
host="vimp-host-$$"
peer="vimp-peer-$$"
user=$(id -un)
test "$(id -u)" != 0
host_created=0
peer_created=0
server_pid=""
cleanup() {
    if [[ -n "$server_pid" ]]; then
        unlink "$out/lease" 2>/dev/null || true
        wait "$server_pid" || true
    fi
    if [[ $peer_created == 1 ]]; then sudo ip netns delete "$peer"; fi
    if [[ $host_created == 1 ]]; then sudo ip netns delete "$host"; fi
}
trap cleanup EXIT
sudo ip netns add "$host"
host_created=1
sudo ip netns add "$peer"
peer_created=1
sudo ip -n "$host" link add port0 type veth peer name port1 netns "$peer"
sudo ip -n "$host" addr add 192.0.2.1/30 dev port0
sudo ip -n "$peer" addr add 192.0.2.2/30 dev port1
for ns in "$host" "$peer"; do sudo ip -n "$ns" link set lo up; done
sudo ip -n "$host" link set port0 up
sudo ip -n "$peer" link set port1 up
# ROCLIC
printf '%s\n' '{"host":"192.0.2.1","port":30120,"maxPlayers":4,"snapshotRateHz":20}' > "$out/config.json"
touch "$out/lease"
sudo ip netns exec "$host" runuser -u "$user" -- "$bin/vimp-server" \
    --config "$out/config.json" --supervisor-lease "$out/lease" --run-for-ms 90000 > "$out/server.log" 2>&1 &
server_pid=$!
for _ in {1..80}; do
    if grep -q 'Waiting for connections' "$out/server.log"; then break; fi
    sleep 0.1
    touch "$out/lease"
done
grep -q 'Waiting for connections' "$out/server.log" || { tail "$out/server.log"; exit 1; }
pids=()
for i in 1 2 3 4; do
    sudo ip netns exec "$peer" runuser -u "$user" -- "$bin/vimp-client" \
        --host 192.0.2.1 --port 30120 --name "Visitor$i" --network-stats-ms 1000 \
        --move east --run-for-ms 30000 > "$out/client$i.log" 2>&1 &
    pids+=("$!")
done
while :; do
    active=0
    for pid in "${pids[@]}"; do
        if kill -0 "$pid" 2>/dev/null; then active=1; fi
    done
    if [[ $active == 0 ]]; then break; fi
    touch "$out/lease"
    sleep 0.5
done
for pid in "${pids[@]}"; do wait "$pid" || { tail "$out"/client*.log; exit 1; }; done
unlink "$out/lease"
wait "$server_pid"
server_pid=""
test "$(grep -c 'Client requested disconnect' "$out/server.log")" -eq 4
python3 tests/session_metrics.py --minimum 24 "$out"/client*.log
sudo ip -n "$host" -s link show port0
sudo ip -n "$peer" -s link show port1
# ROCLIC
