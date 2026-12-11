# Third-party notices for Stall Controller 1.0.1

These notices accompany `stall_controller.irisfw` for the Espressif ESP-Mosaico ESP32-S31. Keep this directory with copies of the firmware. The archive contains a manifest, an application image and a partition table. It uses the recovery firmware installed on the device.

| Delivered file | SHA-256 |
|---|---|
| stall_controller.irisfw | `9d155073ef8d7df1df35b0d823c5193fadf85f5e94f825f617a14a3990c1ae0c` |
| ota_0.bin | `5eea8961a372254aa8f6b8cf36faba4afc4c87fa0fcb446a5587c55a741e56c2` |
| partition-table.bin | `3c26b245870110b955f490e07fe047309b44b098c5adce18a449b1010bb2fd12` |

The application image matched the binary generated alongside the reviewed ELF and linker map. The component inventory uses allocated sections in that map, compiler inputs and their include dependencies. Some entries cover headers that supplied hardware definitions to that build.

## Board platform and runtime

| Component | Notices and license texts |
|---|---|
| Espressif ESP-IDF, commit `7b9cc1ac79f865983f59bb8ff3ff43eb74ff1dbe` | Espressif Systems (Shanghai) and contributors. The drivers, SoC support, drivers' register headers, C/C++ bindings, boot/update support, storage and OS integration use [Apache-2.0](licenses/Apache-2.0.txt), including the Apache option for dual-licensed register headers. License exceptions for incorporated third-party files appear below. |
| ESP-Mosaico BSP 0.2.0 and Mosaico NAND storage, BSP commit `72705d960806c6c0890d465ce2e617ac9ea5beba` | [Apache-2.0](licenses/Apache-2.0.txt). This build uses the board, LCD, connector and NAND support. |
| ESP-Iris 0.2.0 and application-side Mosaico boot/recovery support, utils commit `f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1` | [ESP-Iris license](licenses/ESP-Iris.txt). The app-side boot helper, OTA support and project-identity template carry their own [Apache-2.0](licenses/Apache-2.0.txt) declarations. |
| FreeRTOS Kernel V10.5.1 and the Espressif port | Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved. [MIT](licenses/FreeRTOS.txt). Espressif port portions also carry [Apache-2.0](licenses/Apache-2.0.txt). |
| RISC-V CSR and instruction encoding definitions | Copyright The Regents of the University of California, the libfemto authors and Espressif Systems. [CSR notice](licenses/RISC-V-CSR.txt) · [Encoding notice](licenses/RISC-V-Encoding.txt) |
| Undefined behaviour runtime handlers and TLSF allocator definitions | Linaro Limited, Jiří Zárevúcky, Espressif Systems and Matthew Conte. [UBSan BSD notice](licenses/ESP-IDF-UBSan.txt) · [TLSF BSD notice](licenses/TLSF.txt) |
| Mbed TLS 4.1.1 and TF-PSA-Crypto 1.1.1, Mbed TLS commit `ce3f3485a121c100f58f36d700cb35b060f6e866` | Copyright The Mbed TLS Contributors. Portions copyright 2006–2015 ARM Limited. This distribution uses the Apache-2.0 option for the dual-licensed files. [Mbed TLS terms](licenses/Mbed-TLS.txt) · [TF-PSA-Crypto terms](licenses/TF-PSA-Crypto.txt) |
| Picolibc, Ryu and GCC C++ support, Espressif GCC 16.1.0 | This product includes software developed by the University of California, Berkeley. Copyright statements, per-file terms, GPL text and GCC Runtime Library Exception are in the [runtime notices](toolchain/README.md). |

## Display, USB and storage

| Component and build version | Notices and license texts |
|---|---|
| LVGL 9.5.0 | Copyright (c) 2025 LVGL Kft. Additional notices include Copyright 2023 NXP for the FreeRTOS interface and Copyright (c) 2024 EDGEMTech Ltd. for the gesture interface. [LVGL MIT](licenses/LVGL.txt) · [Cubic Bézier routine](licenses/LVGL-Cubic-Bezier.txt) |
| LVGL built-in 14 px font, including symbols | The compiled `lv_font_montserrat_14` data includes glyphs derived from Montserrat Medium and the Font Awesome 5 webfont, distributed under SIL OFL 1.1. [Montserrat attribution and terms](licenses/LVGL-font-Montserrat.txt) · [Fonticons attribution and terms](licenses/LVGL-font-FontAwesome5.txt) |
| espressif/esp_lvgl_adapter 0.6.2, esp_lcd_co5300 2.2.0, esp_lcd_touch 1.2.1, esp_lcd_touch_cst9220 0.1.2 | [LVGL adapter](licenses/ESP-LVGL-adapter.txt) · [Display/touch drivers](licenses/Apache-2.0.txt) |
| espressif/libpng 1.6.59~1 and espressif/zlib 1.4.0 | [libpng source terms](licenses/libpng.txt) · [libpng component notice](licenses/libpng-component.txt) · [zlib](licenses/zlib.txt) · [Espressif wrapper source declarations](licenses/Apache-2.0.txt) |
| espressif/tinyusb 0.21.0~6 and espressif/esp_tinyusb 2.4.0 | [TinyUSB MIT](licenses/TinyUSB.txt) · [CDC, FIFO, controller and configuration contributors](licenses/TinyUSB-additional-notices.txt) · [STMicroelectronics register definitions](licenses/TinyUSB-ST-registers.txt) · [Espressif integration](licenses/Apache-2.0.txt) |
| espressif/spi_nand_flash 1.4.4 and espressif/dhara 1.1.0 | SPI NAND code includes Copyright 2022 mikkeldamsgaard project and Espressif contributions. [Apache-2.0](licenses/Apache-2.0.txt) · [Dhara ISC notice](licenses/Dhara.txt) |
| joltwallet/littlefs 1.23.0 and littlefs 2.11 | [Espressif port MIT notice](licenses/LittleFS-ESP-port.txt) · [littlefs BSD notice](licenses/LittleFS.txt) |
| espressif/esp_codec_dev 2.0.0-beta5 interface headers used by the BSP | The Espressif Modified MIT license limits these headers to use in conjunction with Espressif products. The image targets Espressif ESP32-S31. [License text](licenses/ESP-codec-device-headers.txt) |

## Sensor code

| Component | Notices and license texts |
|---|---|
| Bosch Sensortec BME280 SensorAPI v3.5.1 | [Bosch BSD-3-Clause notice](licenses/Bosch-BME280.txt) |
| Bosch definitions included through the board's BMI270 and BMM150 interfaces | [BMI270 (2025)](licenses/Bosch-BMI270-headers.txt) · [BMM150 (same Bosch 2020 BSD-3-Clause terms)](licenses/Bosch-BME280.txt) |
| DFRobot_MICS vendor register and transfer-curve reference, commit `5f3177aeb8e824ad43151b60d4efd7e74057d04d` | [DFRobot MIT notice](licenses/DFRobot-MiCS.txt) |
