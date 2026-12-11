# ESP-Mosaico 传感器接线

本工程使用 ESP32-S31 ESP-Mosaico CoreBoard 和 BaseBoard。两块数字传感器板共用一组 3.3 V I²C 线。Sharp 粉尘探头另用 5 V 供电，经开漏驱动和电阻分压连接主控。新泵的电源和控制线暂时留空。可打印的接线图共两页，第 1 页是数字线束，第 2 页是 Sharp 裸探头转接电路。[下载 A4 接线图](wiring.pdf)

[打开全尺寸逐针装配图](pin-wiring.svg)

![ESP-Mosaico 底板背面 H1、H2 与环境板、气体板、粉尘探头的逐针接线](pin-wiring.svg)

## 在底板上找到针脚

`H2-16` 表示底板 H2 排座的第 16 脚。两侧的 2 × 10 排座相对旋转 180°。对照乐鑫 V1.2 的 BaseBoard-A **背面**照片，把板名转到正向可读，右侧为 H2，左侧为 H1。以实物丝印为准，断开 USB 并关机后，可用通断档核对侧面插孔与同名背面焊盘。CoreBoard 修订号看核心板自身丝印。[底板背面参考照片](https://raw.githubusercontent.com/espressif/esp-dev-kits/master/docs/_static/esp-mosaico/esp-mosaico-v1.2-baseboard-back.png) · [V1.0 排针表](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s31/esp-mosaico/user_guide_v1.0.html#module-interface) · [V1.2 排针表](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s31/esp-mosaico/user_guide.html#module-interface)

## 环境板和气体板逐针接线

每行是一条电气网络。SEN0335 选择 V1 或 V2 中的一块，然后分接同一行的 SEN0377 端子。两种模块的电源针编号不同。

| ESP-Mosaico 底板 | SEN0335 V1 七针 | SEN0335 V2 五针 | SEN0377 Gravity 四针 |
|---|---|---|---|
| H2-19 · 3.3 V 输出 | 1 · VCC | 1 · 3V3 | 4 · VCC |
| H2-20 · GND | 2 · GND | 2 · GND | 3 · GND |
| H2-14 · GPIO1 / SCL | 3 · SCL | 3 · SCL | 2 · SCL |
| H2-16 · GPIO0 / SDA | 4 · SDA | 4 · SDA | 1 · SDA |
| 留空 | 5 · INT，6 · WAKE，7 · RST | 5 · INT | — |

| 模组 | 本固件使用的 7 位地址 | 上电前设置 |
|---|---|---|
| SEN0335 V1 · CCS811 + BME280 | CCS811 `0x5B`，BME280 `0x76` | 桥接 **CCS811** 的地址选择焊盘，BME280 焊盘保持默认。ESP-Mosaico V1.0 与板载触摸控制器共用总线，触摸占用 `0x5A`。 |
| SEN0335 V2 · ENS160 + BME280 | ENS160 `0x53`，BME280 `0x76` | 保持原厂默认地址。用模块丝印区分 3V3、GND 和 INT。 |
| SEN0377 · MiCS-4514 模组 | `0x75` | 选择 I²C 模式，按板上标识将 A0 和 A1 都设为 0。用成品 Gravity 数字接口板接入。 |

固件在扩展端使用 100 kHz I²C。V1.2 由独立扩展总线提供相同的 SDA、SCL 针脚。逐块接线时先断电，恢复供电后核对空闲 SDA、SCL 均约为 3.3 V。SEN0377 含加热器，应在两块板都接入后复测电源电压。[SEN0335 V1 引脚与地址焊盘](https://wiki.dfrobot.com/sen0335/docs/19242) · [SEN0335 V2 引脚](https://wiki.dfrobot.com/sen0335/) · [SEN0377 引脚](https://wiki.dfrobot.com/sen0377/) · [SEN0377 拨码表](https://wiki.dfrobot.com/sen0377/docs/20721)

## Sharp 粉尘探头与 DFR0280 V1.0

GP2Y1010AU0F 采用低电平点亮的 LED 控制端和模拟输出 Vo。按下表装配保护电路，再将 DFR0280 的 J1 通过原配防呆六芯线接入探头。下表中的 J2、J3 均为**适配板上的接口**。[适配板外观](https://www.dfrobot.com/product-1063.html) · [DFR0280 V1.0 原理图](https://dfimg.dfrobot.com/enshop/image/data/DFR0280/Dust%20Sensor%20Adapter%20V1.0%20SCH.pdf)

| ESP-Mosaico 底板 | 板间电路 | DFR0280 |
|---|---|---|
| H2-18 · 5V_OUT | 传感器供电 | J2 VCC |
| H2-20 · GND | 共地；连接 Q1 源极、100 kΩ 与 4.70 kΩ 电阻的接地端 | J2 GND |
| H2-7 · GPIO17 | 经 100 Ω 到 AO3400A 的栅极，栅极经 100 kΩ 下拉至地。Q1 漏极驱动 LED | J2 D 接漏极 |
| H1-4 · GPIO47 / ADC1 | J3 A 经 10.0 kΩ 到 ADC 节点，节点经 4.70 kΩ 到地。两只分压电阻用 1% 精度 | J3 A 接 10.0 kΩ 输入端 |
| 留空 | 5 V 和 GND 已从 J2 引入。USB 供电时 H2-17（5V_IN）也留空 | J3 VCC、J3 GND |

使用裸探头时，保留上表中的 Q1 和分压网络，并按下表连接六个脚。DFR0280 V1.0 已装有此处的 150 Ω 与 220 µF。插头线端和插座触点的左右顺序随观察面改变，按原厂外形图寻找 1 脚。[Sharp 插座图，第 2 页](https://global.sharp/products/device/lineup/data/pdf/datasheet/gp2y1010au_e.pdf) · [Sharp 应用电路，§6](https://global.sharp/products/device/lineup/data/pdf/datasheet/gp2y1010au_appl_e.pdf) · [AO3400A 封装与引脚](https://www.aosmd.com/sites/default/files/res/datasheets/AO3400A.pdf)

| 探头 / J1 脚 | 信号 | 裸探头接法 |
|---|---|---|
| 1 | V-LED | H2-18 的 5 V 经 150 Ω 串入。220 µF 电容正极接此节点，负极接脚 2。 |
| 2 | LED-GND | 接 H2-20 地。 |
| 3 | LED | 接 Q1 漏极。GPIO17 输出高时 Q1 导通，LED 点亮。 |
| 4 | S-GND | 接 H2-20 地。 |
| 5 | Vo | 接 10.0 kΩ 上端，经分压送 H1-4。 |
| 6 | Vcc | 直接接 H2-18 的 5 V。 |

## 首次通电与验收

1. **空板测电源。** 用 USB 数据线启动固件。BSP 使能扩展电源后，测 H2-19、H2-18 对 H2-20，预期分别约为 3.3 V 和 5 V。关机后再接第一块外设。
2. **分模块确认。** 接入一块环境板，核对 BME280 状态和温湿压。再接 SEN0377，核对原始通道与预热状态。eCO₂ 是环境传感器估算值，MiCS 的不同气体估计来自交叉敏感通道。
3. **先测分压，再启用粉尘驱动。** 保持板上供电，暂时断开 Vo。将共地的已知 1.00 V、3.00 V 分别加在 10.0 kΩ 输入端，ADC 节点应约为 0.320 V、0.959 V。断电，移除测试源并接回 Vo。确认其他扩展模块未占用 GPIO47 和 GPIO17，再打开 `CONFIG_STALL_SHARP_DUST` 重编译运行。
4. **看脉冲而非平均电压。** 在 GPIO17、探头脚 3 和 Vo 观察波形。目标周期为 10 ms，LED 点亮 320 µs，固件在点亮后约 280 µs 启动采集。Sharp 给出的容许周期为 9–11 ms、点亮宽度为 300–340 µs。固件报告 `timing_miss` 时丢弃该样本。当前锁定的 SDK 输出原始 ADC 计数，实际波形、洁净基线及粉尘响应需在装配后记录。[Sharp 时序要求](https://global.sharp/products/device/lineup/data/pdf/datasheet/gp2y1010au_appl_e.pdf)

## 待定的新气泵

当前硬件版本采用被动取样，泵保持断电，固件报告 `pump=disabled`。选定驱动器和供电前，需取得新泵型号、接口针序、额定及启动电流、使能电平或控制协议、进排气标记和允许背压。首轮测试在空载夹具上使用限流电源，测带管流量和启动压降，同时观察主控是否复位。安装时，将进气口与排气口分开，并将泵、电线和接插件固定在动物接触范围之外。
