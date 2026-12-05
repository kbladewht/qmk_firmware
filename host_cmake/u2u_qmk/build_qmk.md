# `build.sh` 编译设计说明

`build.sh` 用于把 QMK 的键盘与 VIA 功能，和本项目的 RP2350 USB Host/Device 固件组合成一个可刷写的 UF2。它不是单独调用 QMK 的常规编译流程：脚本分两阶段构建，先生成 QMK 对象文件，再由 Pico SDK 完成最终固件链接。

## 两阶段构建

### 1. 编译 QMK 部分

脚本先运行：

```sh
qmk compile -kb u2u/ull/v17 -km core0test \
    -e BUILD_DIR=build_out/qmk_core0 \
    -e SILENT=true -j 8
```

这一步用 `u2u/ull/v17` 键盘和 `core0test` keymap 配置编译 QMK，并将构建产物放到 `build_out/qmk_core0`。`core0test` 启用 VIA、Raw HID、QMK Console 和自定义 EEPROM 后端；最终固件会在 **core0** 调用 QMK 的键盘初始化及任务函数。

### 2. 链接 Pico USB 固件

然后脚本在 `host_cmake/u2u_qmk` 下运行 CMake，选择 `PICO_BOARD=pico2`，再构建 `usb_device`。顶层 [CMakeLists.txt](./CMakeLists.txt) 导入 Pico SDK、PIO USB 代码和 USB 固件目标；[usb_device/CMakeLists.txt](./usb_device/CMakeLists.txt) 从第一阶段取出所需 QMK 对象，并与本项目的 Host/Device、VIA Raw HID、Flash EEPROM 及 TinyUSB 代码一起链接。

这样分成两步，是因为固件需要复用 QMK 构建系统生成的键盘、Quantum、VIA 和 EEPROM 对象，同时使用 Pico SDK 构建 RP2350 的双核程序和 USB 栈。CMake 在链接前会检查 QMK 对象文件是否存在；缺少对象时会提示先运行 `build.sh`。

## 固件运行结构

- **core0**：运行 QMK 键盘任务、VIA Raw HID 和原生 USB Device。
- **core1**：运行 PIO USB Host，负责与外接 USB HID 设备通信。
- 调试输出同时支持 CDC 虚拟串口和 QMK Console HID 接口。使用 `qmk console` 查看输出；CDC 串口仍可作为备用日志通道。
- QMK Console 使用 16 KiB FIFO 缓冲日志；客户端打开设备后通过专用 HID 中断 OUT 端点发送就绪握手，固件再开始回放缓存，并在主机完成 HID 报告读取后移除对应数据。缓冲区满时保留较早日志并丢弃新日志。标准 QMK CLI 需要应用 [qmk_console_ready.patch](./qmk_console_ready.patch)；CDC 输出不受此缓存策略影响。
- 可用 `python -c "import qmk_cli.subcommands.console as c; print(c.__file__)"` 定位当前 CLI 模块；从它所在的 `site-packages` 目录运行 `patch -p1 < /path/to/qmk_console_ready.patch`。重装或升级 QMK CLI 后需要重新应用补丁。
- 启动时先初始化原生 USB Device，再持续运行 TinyUSB 任务，直到设备完成配置（`tud_mounted()`）才启动 QMK，避免 QMK 初始化干扰 USB 枚举；不使用固定延时或超时。电脑未连接或枚举失败时，QMK 不会启动，但 USB Device 和 PIO USB Host 仍保持运行并等待连接。日志报告 USB 枚举等待时间、`keyboard_setup`、`keyboard_init`、Raw HID 初始化各阶段耗时及 QMK 核心总耗时；VIA 日志会报告初始化总耗时，以及 EEPROM 无效时各重置阶段的耗时。
- VIA 会自动启用 Bootmagic。RP2350 的 ChibiOS 系统时钟为 1 MHz，Pico 平台的 `chThdSleep()` 现将每个系统 tick 按 1 微秒交给 Pico SDK，避免把 30 ms 误当成 30,000 ms。
- 最终链接配置将 4 MiB Flash 的末尾 256 KiB 保留给 VIA EEPROM 快照，应用程序 Flash 区域相应限制为 `0x3C0000` 字节，避免固件覆盖配置数据。

Flash 保存期间，固件会请求 core1 暂停 PIO USB Host，再进行安全 Flash 操作，完成后恢复 Host。QMK Console 会记录快照开始/结束、每个擦除扇区和写入页的耗时及错误码，便于区分 Host 暂停等待与实际 Flash 操作耗时。由于固件配置及调度方式，Host 在写入期间可能短暂停止传输。

## 环境与运行

脚本面向 **MSYS2 MINGW64 Bash** 环境，要求 `qmk`、`cmake`、`make` 和 Pico SDK 可用。默认从仓库同级目录查找 Pico SDK：

```text
../Pico-PIO-USB_offical/pico-sdk
```

如果 SDK 不在默认位置，可以在运行脚本前设置 `PICO_SDK_PATH`。脚本会先检查 SDK 的 `external/pico_sdk_import.cmake`，再开始构建。

在 MSYS2 MINGW64 终端中，从仓库根目录运行：

```sh
bash host_cmake/u2u_qmk/build.sh
```

也可以直接在脚本目录运行：

```sh
./build.sh
```

`set -e` 使脚本在任一阶段失败时立即停止，避免把不完整或过期的构建误认为成功。

## 输出与可选自动刷写

生成的 UF2 路径：

```text
build_out/u2u_qmk/usb_device/usb_device.uf2
```

默认只构建，不刷写。设置 `AUTO_COPY` 为非零值后，脚本会把该 UF2 交给仓库根目录的 `cp.sh`：

```sh
AUTO_COPY=1 bash host_cmake/u2u_qmk/build.sh
```

`cp.sh` 会等待 RP2350 进入 BOOTSEL 后出现 `E:` 驱动器，将 UF2 复制为 `flash.uf2`，并等待驱动器消失。若没有进入 BOOTSEL 或盘符不是 `E:`，自动复制会失败；此时可以手动将生成的 UF2 复制到设备的 BOOTSEL 驱动器。

刷入固件后，在 QMK 环境中运行 `qmk console` 查看 QMK Console 和设备诊断日志；运行 `qmk console -l` 可以列出可用的控制台设备。日志仍同时输出到 CDC 虚拟串口。
