# ESP-Mosaico 原生固件的构建与 USB 验证

目标为 ESP32-S31、16 MiB 主 Flash、Vibe Mode ABI 2。保留 Vibe Mode 的方式是用乐鑫工具安装本工程的 `.irisfw` 包。包包含本程序及项目分区表。安装会替换正在使用的应用，并可能更改应用区布局；如要保留现有 IDEA，先在 Vibe Mode 的 Develop 菜单保存当前应用。安装前断开外部执行器电源。

## 从源码重建

以下步骤适用于 Linux / Bash。需安装 Git、Python 3.10 以上、CMake、Ninja、gperf、Python 开发头文件、编译工具和 rsync。用以下三个提交可复现开发环境。独立 BSP 提供 NAND 存储组件，Vibe 工具提供应用恢复和 USB 日志组件。以下命令假设当前目录是本工程的 `firmware/`。

```bash
export STALL_FW_DIR="$PWD"
export STALL_SDK_DIR="$HOME/esp/stall-controller-sdk"
export IDF_PATH="$STALL_SDK_DIR/esp-idf"
export MOSAICO_VIBE_DIR="$STALL_SDK_DIR/esp-mosaico-vibe"
export MOSAICO_BSP_ROOT="$STALL_SDK_DIR/esp-mosaico-bsp"
mkdir -p "$STALL_SDK_DIR"

# 首次运行，用独立空目录取得三个仓库。
pin_repo() {
    git init "$1" &&
    git -C "$1" remote add origin "$2" &&
    git -C "$1" fetch --depth=1 origin "$3" &&
    git -C "$1" checkout --detach FETCH_HEAD
}
pin_repo "$IDF_PATH" https://github.com/espressif/esp-idf.git 7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe
pin_repo "$MOSAICO_VIBE_DIR" https://github.com/esp-mosaico/esp-mosaico-vibe.git 1fbf0f704e8a30d2acdc7d4416d5895cfc96dd45
pin_repo "$MOSAICO_BSP_ROOT" https://github.com/esp-mosaico/esp-mosaico-bsp.git 72705d960806c6c0890d465ce2e617ac9ea5beba
git -C "$IDF_PATH" submodule update --init --recursive --depth=1 --jobs=6
git -C "$MOSAICO_VIBE_DIR" submodule update --init --recursive --depth=1
"$IDF_PATH/install.sh" esp32s31
. "$IDF_PATH/export.sh"

# USB/Iris 工具使用独立 Python 环境，以免改动 ESP-IDF 依赖。
python3 -m venv "$STALL_SDK_DIR/iris-venv"
export ESP_IRIS_PYTHON="$STALL_SDK_DIR/iris-venv/bin/python"
"$ESP_IRIS_PYTHON" -m pip install -r "$MOSAICO_VIBE_DIR/submodule/esp-mosaico-utils/ESP-Iris/components/esp_iris/tools/requirements.lock"
"$STALL_FW_DIR/build.sh" release
```

如需启用可选传感器或设置参数，在相同环境运行 `./build.sh menuconfig` 并保存，再用 `./build.sh` 构建。自定义设置保存在该工程的缓存内。`./build.sh release` 使用独立构建目录，从版本库默认配置重新生成台架镜像。两种方式均输出同名安装包，安装前核对刚构建的配置。

后续构建复用这三个工程目录，重新设置上述变量并激活 IDF，再运行 `firmware/build.sh`。脚本把固件源码复制到用户缓存内的独立工作目录，可在含有空格与冒号的原档案目录下执行。成功时会打印 ELF 和调试文件目录，并将安装包与 SHA-256 放入 `release/`。

## 安装演练与验收

在主机连接目标 Mosaico 并进入 Vibe Mode 后运行。首次枚举可能显示 `ESP-Iris Mosaico Vibe Mode` 的两个串口，端口号随重新枚举变化。用户需有两个接口的读写权限。若 Linux 报权限错误，在终端执行 `sudo usermod -aG dialout "$USER"` 后重新登录，或由管理员仅向当前两个设备节点授予临时 ACL。临时 ACL 在设备重新枚举后可能需要重新设置。

```bash
cd "$STALL_FW_DIR/.."
./tools/device.sh list
./tools/device.sh status
```

记录实时返回的 Device ID、Boot ID、Vibe 版本。本包要求兼容 `esp-mosaico/v2` 和 Recovery 版本至少 0.2.0。若现场有多台 Mosaico，则将确认的 Device ID 作为各命令的第二个参数。确认现有应用允许替换后执行。

```bash
./tools/device.sh install
./tools/device.sh status
./tools/device.sh logs
```

验收时确认设备 ID 一致，启动 ID 已更新，固件角色为 normal、应用名为 `stall_controller`，再核对应用启动日志、屏幕读数及缺失外设的状态。全程保持气泵供电断开。如出现布局或版本不兼容，保存诊断并核对设备上的 Vibe 版本；全片擦写会影响现有应用及配置。[乐鑫设备模式](https://github.com/esp-mosaico/esp-mosaico-vibe/blob/1fbf0f704e8a30d2acdc7d4416d5895cfc96dd45/docs/device-modes_CN.md) · [官方升级与日志命令](https://github.com/esp-mosaico/esp-mosaico-vibe/blob/1fbf0f704e8a30d2acdc7d4416d5895cfc96dd45/docs/mosaico-cli_CN.md)
