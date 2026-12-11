#!/usr/bin/env bash
# Linux helper for the prebuilt .irisfw. Install is the only command that writes firmware.
set -euo pipefail
project=$(cd "$(dirname "$0")/.." && pwd -P)
action=${1:-list}
case "$action" in
    list|status|install|logs|files) ;;
    *) echo "Usage: $0 {list|status|install|logs|files} [Iris device ID]" >&2; exit 2 ;;
esac
sdk=${MOSAICO_VIBE_DIR:-"${XDG_CACHE_HOME:-$HOME/.cache}/stall-controller/usb-sdk"}
pin=1fbf0f704e8a30d2acdc7d4416d5895cfc96dd45
if [[ ! -f "$sdk/mosaico.py" ]]; then
    if [[ -e "$sdk" ]]; then echo "SDK path already exists: $sdk" >&2; exit 2; fi
    mkdir -p "$(dirname "$sdk")"
    tmp_sdk=$(mktemp -d "$(dirname "$sdk")/usb-sdk.XXXXXXXX")
    trap 'rm -rf "$tmp_sdk"' EXIT
    git init -q "$tmp_sdk"
    git -C "$tmp_sdk" remote add origin https://github.com/esp-mosaico/esp-mosaico-vibe.git
    git -C "$tmp_sdk" fetch --depth 1 origin "$pin"
    git -C "$tmp_sdk" checkout -q --detach FETCH_HEAD
    git -C "$tmp_sdk" submodule update --init --depth 1 --jobs 2
    mv -T "$tmp_sdk" "$sdk"
fi
[[ $(git -C "$sdk" rev-parse HEAD) == "$pin" ]] || { echo "Unexpected Vibe SDK version" >&2; exit 2; }
[[ $(git -C "$sdk/submodule/esp-mosaico-utils" rev-parse HEAD) == f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1 ]] || { echo "Unexpected Iris tools version" >&2; exit 2; }
py=${MOSAICO_PYTHON:-python3}
if ! "$py" -c 'import ensurepip' 2>/dev/null && command -v uv >/dev/null; then
    py=$(uv python find --managed-python)
fi
# Give bundle installation a project scope without passing the mutually exclusive
# --project / --bundle options. Keep local settings outside the SDK checkout.
sdk=$(realpath "$sdk")
cache_key=$(printf '%s' "$project" | sha256sum | cut -c1-16)
workspace="${XDG_CACHE_HOME:-$HOME/.cache}/stall-controller/$cache_key/device"
mkdir -p "$workspace"
export MOSAICO_WORKSPACE="$workspace/.mosaico.json"
"$py" - "$sdk" "$project/firmware" "$MOSAICO_WORKSPACE" <<'PYCONF'
import json, os, sys, tempfile
from pathlib import Path
sdk, fw, output = map(Path, sys.argv[1:])
config = json.loads((sdk / ".mosaico.json").read_text())
config["workspace"]["default_project"] = str(fw)
config["workspace"]["projects_dir"] = str(fw.parent)
for key, folder in config["dependencies"].items():
    config["dependencies"][key] = str(sdk / folder)
with tempfile.NamedTemporaryFile("w", dir=output.parent, delete=False) as f:
    json.dump(config, f)
os.replace(f.name, output)
PYCONF
args=()
if [[ -n ${2:-} ]]; then args+=(--device-id "$2"); fi
cd "$sdk"
case "$action" in
    list) exec "$py" mosaico.py iris list --details --json ;;
    status) exec "$py" mosaico.py iris device-status "${args[@]}" --json ;;
    logs) exec "$py" mosaico.py iris logs "${args[@]}" --snapshot ;;
    files)
        # Instantiate the pinned Python environment before opening its local Workbench.
        "$py" mosaico.py iris list --json >/dev/null
        runtime=$("$py" - "$sdk" <<'PYRUNTIME'
from pathlib import Path
import sys
sdk = Path(sys.argv[1])
root = sdk / "submodule/esp-mosaico-utils"
sys.path.insert(0, str(root / "mosaico-tools/tools"))
from mosaico_cli.gateway import iris_environment_root
print(iris_environment_root(root / "ESP-Iris") / "bin/python")
PYRUNTIME
)
        exec "$runtime" "$sdk/submodule/esp-mosaico-utils/ESP-Iris/components/esp_iris/tools/esp_iris.py" \
            web --listen 127.0.0.1 --no-discover-mdns
        ;;
    install)
        (cd "$project/release" && sha256sum -c SHA256SUMS)
        exec "$py" mosaico.py iris system-update --bundle "$project/release/stall_controller.irisfw" "${args[@]}"
        ;;
esac
