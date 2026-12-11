# Stall Controller for ESP-Mosaico

运输马厩的环境记录器，使用乐鑫 ESP-Mosaico（ESP32-S31）显示测点读数，通过 USB 输出实时数据，并将采样记录保存在板载 NAND。1.0.1 是被动取样台架版。固件支持 SEN0335 环境板、SEN0377 气体板和可选 Sharp 粉尘探头。新泵的接口待确定。

## 接线、设计与样本

![ESP-Mosaico 底板与传感器的逐针接线图](docs/pin-wiring.svg)

| 从哪里开始 | 内容 |
|---|---|
| [项目背景](docs/background.md) | 马夫门上的取样位置、照料人员如何使用记录、历史原型和新版的关系 |
| [逐针装配图](docs/pin-wiring.svg) · [接线说明](docs/hardware.md) · [可打印电气图](docs/wiring.pdf) | H1/H2 焊盘方向、两款 SEN0335 和 MiCS 的具体脚号、Sharp 的 5 V 支路、LED 驱动和 ADC 分压 |
| [设计需求与验收](docs/requirements.md) · [技术方案](docs/technical-design.md) | 传感器识别、预热、空值处理、取样方式、存储格式、已验证和待测项目 |
| [构建与上板](docs/build.md) · [固件入口](firmware/main/controller.c) | 固定版本的 ESP-IDF、BSP、Vibe 工具，以及 USB 安装和数据取回步骤 |
| [可复核样本](samples/README.md) | 主机模拟数据和 1.0.1 的实板 USB、NAND 记录 |

## 在电脑上运行测试

Linux 系统需有 Bash、C11 编译器和 Python 3。在仓库根目录执行：

```bash
./tests/run.sh
```

测试直接编译固件中的传感器驱动、存储和编码模块，覆盖器件识别、预热与掉线、记录分段、写入失败和 JSONL 转 CSV。固定样本可以直接比较导出结果。

## 在主板上运行

1. 克隆仓库后即可使用 `release/stall_controller.irisfw`，也可[下载包含固件、校验值和依赖声明的 1.0.1 发布包](https://github.com/dualtransparency/stall-controller-esp-mosaico/releases/tag/v1.0.1)。运行 `(cd release && sha256sum -c SHA256SUMS)` 校验安装包。若需改动代码或启用粉尘通道，按[构建说明](docs/build.md)从源码构建。
2. 在 Linux 上通过 USB 连接目标主板并进入 Vibe Mode。在仓库根目录执行下列命令，核对板卡身份。安装会替换当前应用，需要保留的旧应用应先备份。

   ```bash
   ./tools/device.sh list
   ./tools/device.sh status
   ./tools/device.sh install
   ./tools/device.sh status
   ```

3. 屏幕上的 Sample 约每秒递增，USB 输出同序号的 JSON，机内文件每五个样本保存一行。单击 **Finish recording** 可结束本次文件写入。执行 `./tools/device.sh files` 打开本地 Workbench，从 **Files → stall** 取回 JSONL。

1.0.1 在仅接 USB 的主板上取得了 111 条连续实时样本，板载存储读回 59 行。外接数字模块当时没有应答，粉尘和气泵保持关闭。接好传感器后的计量精度和泵启停时的整机表现仍待实测。[实板样本与验证结果](samples/README.md)

Bosch 驱动附带[原始许可](firmware/main/bosch/LICENSE)。已编译固件的依赖声明见[固件随附通知](release/notices/THIRD_PARTY_NOTICES.md)。接线 PDF 所用的字体说明见[文档字体通知](docs/font-notices/)。
