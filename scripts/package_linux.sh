# ROCLIC
set -euo pipefail

if [[ $# -ne 1 ]]; then
  printf '%s\n' 'Usage: bash scripts/package_linux.sh staging-directory' >&2
  exit 1
fi
mkdir -p -- "$1"
output="$(cd -- "$1" && pwd)"
cd -- "$(dirname -- "$0")/.."
version="$(tr -d '\r\n' < VERSION.txt)"
package="VIMP-$version-linux-x64"
stage="$output/$package"
if [[ -e "$stage" ]]; then
  printf 'Packaging requires a fresh staging directory: %s\n' "$stage" >&2
  exit 1
fi

cmake --install build/linux --strip --prefix "$stage"
mkdir -p -- "$stage/licenses" "$stage/docs"
cp -- README.md CHANGELOG.md THIRD_PARTY_NOTICES.md "$stage/"
for dependency in gamenetworkingsockets spdlog nlohmann-json entt lua sol2 sqlite3 openssl protobuf abseil fmt utf8-range; do
  cp -- "vcpkg_installed/x64-linux/share/$dependency/copyright" "$stage/licenses/$dependency.txt"
done
find docs -maxdepth 1 -type f -name '*.md' ! -name 'VALIDATION.md' -exec cp -- '{}' "$stage/docs/" \;

# ROCLIC
python tests/cli_smoke.py --bin-dir "$stage/bin" --config "$stage/configs/server.json" \
  --resources "$stage/examples/resources" --interactive
python tests/managed_smoke.py --bin-dir "$stage/bin" --config "$stage/configs/server.json" \
  --services "$stage/services"
python tests/sdk_smoke.py --tool "$stage/bin/vimp-resource" --schema "$stage/sdk/resource.schema.json" \
  --version "$version"
python tests/resource_profile_smoke.py --bin-dir "$stage/bin" --scenario "$stage/examples/scenarios/harbor"
python tests/resource_storage_smoke.py --bin-dir "$stage/bin"
rm -f -- "$stage/cli-smoke.json"

printf '%s\n' "VIMP $version Alpha" \
  './bin/vimp-server --config ./configs/server.json' \
  './bin/vimp-client --name Player --interactive walk' \
  'Prueba el escenario del puerto:' \
  './bin/vimp-server --world empty --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources' \
  'Consulta docs/PANEL.md para iniciar el panel de administración.' \
  "Resultados de CI: https://github.com/ROCLIC/VIMP/actions/runs/${GITHUB_RUN_ID:-}" > "$stage/START-HERE.txt"
timestamp="$(git show -s --format=%ct HEAD)"
tar -C "$output" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$timestamp" \
  -czf "$output/$package.tar.gz" "$package"
# ROCLIC
