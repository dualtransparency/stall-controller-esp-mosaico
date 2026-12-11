#!/usr/bin/env bash
# Build a native install bundle. No device access is needed.
set -euo pipefail
mode=${1:-build}
case "$mode" in
    build|menuconfig|release) ;;
    *) echo 'Usage: build.sh [build|menuconfig|release]' >&2; exit 2 ;;
esac
source_dir=$(cd "$(dirname "$0")" && pwd -P)
: "${IDF_PATH:?Activate the pinned ESP-IDF environment first}"
: "${MOSAICO_VIBE_DIR:?Set the pinned Vibe workspace path}"
: "${MOSAICO_BSP_ROOT:?Set the pinned BSP path}"

check_revision() {
    if [[ $(git -C "$1" rev-parse HEAD) != "$2" ]]; then
        echo "Unexpected SDK revision at $1 (required $2)" >&2
        exit 2
    fi
}
check_revision "$IDF_PATH" 7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe
check_revision "$MOSAICO_VIBE_DIR" 1fbf0f704e8a30d2acdc7d4416d5895cfc96dd45
check_revision "$MOSAICO_BSP_ROOT" 72705d960806c6c0890d465ce2e617ac9ea5beba
check_revision "$MOSAICO_VIBE_DIR/submodule/esp-mosaico-utils" f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1
export ESP_IRIS_PYTHON="${ESP_IRIS_PYTHON:-$(command -v python)}"
"$ESP_IRIS_PYTHON" -c 'import serial, zeroconf, aiohttp, cryptography'

# IDF component paths must survive CMake, Ninja and the native tool PATH.
# Stage in a clean path even when the historical project name contains ':'.
source_key=$(printf '%s' "$source_dir" | sha256sum | cut -c1-16)
stage="${XDG_CACHE_HOME:-$HOME/.cache}/stall-controller/$source_key"
if [[ $mode == release ]]; then
    # The release profile always starts from checked-in sdkconfig.defaults.
    stage="$stage/baseline"
fi
mkdir -p "$stage"
exec 9>"$stage/build.lock"
flock 9
mkdir -p "$stage/project"
for file in CMakeLists.txt partitions.csv sdkconfig.defaults; do
    cp -p "$source_dir/$file" "$stage/project/$file"
done
rsync -a --delete "$source_dir/main/" "$stage/project/main/"
ln -sfnT "$MOSAICO_BSP_ROOT" "$stage/project/board-sdk"
if [[ -f "$source_dir/dependencies.lock" ]]; then
    cp -p "$source_dir/dependencies.lock" "$stage/project/dependencies.lock"
fi
if [[ $mode == menuconfig ]]; then
    idf.py -C "$stage/project" menuconfig
    exit
fi
if [[ $mode == release ]]; then
    rm -f "$stage/project/build/sdkconfig"
fi
idf.py -C "$stage/project" system-update-bundle
mkdir -p "$source_dir/../release"
install -m 0644 "$stage/project/build/stall_controller-system-update.irisfw" "$source_dir/../release/stall_controller.irisfw"
(cd "$source_dir/../release" && sha256sum stall_controller.irisfw > SHA256SUMS)
printf 'Firmware: %s\nBuild including ELF: %s\n' "$source_dir/../release/stall_controller.irisfw" "$stage/project/build"
