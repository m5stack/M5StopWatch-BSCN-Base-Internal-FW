# PY32L020 IAP 升级

This target is a small polling-based IAP bootloader:

- HSI system clock: 24 MHz
- USART1 on PA3, half-duplex receive
- Serial format: 115200 baud, 8 data bits, no parity, 1 stop bit
- USART1 RXNE and receive error interrupts enabled; the ISR assembles one IAP packet
- Hardware CRC clock enabled and calculation unit reset at startup
- Flash page erase/program/verify and complete APP CRC validation
- APP validity check and vector-table/MSP jump at `0x08001000`
- Conditional IWDG feed in the main loop; it only feeds when the APP configuration matches prescaler 32 and reload 3072
- IAP is limited to the first 4 KB; the final 2 KB is an optional user-data update area
- Release and Debug builds use `-O1`; fixed 24 MHz UART/SysTick setup avoids unused LL initialization code

The protocol uses `0x99` to enter frame mode, followed by `0xAA` framed START/DATA/END packets. DATA and END packets carry one 128-byte Flash page. The host selects the update scope through the generated file: END at `0x08005780` finishes an APP-only update; END at `0x08005F80` finishes an APP plus user-data update. Both forms start at `0x08001000` and use continuous page addresses. Protothreads are not used; `APP_IapTask()` is called from the main loop.

## 串口升级

首次烧录请使用[完整固件](../../firmware/2026-12-25-0x01)中的 HEX，或将合并 BIN 写入 `0x08000000`。主控 GPIO0 与 PY32 PA3 通过带上拉的单线开漏总线通信（115200，8N1）。发送后必须释放总线，不能直接并接普通推挽 USB-UART TX。

| 升级文件 | 写入范围 | 对用户数据的影响 |
| --- | --- | --- |
| [app_without_flash.h](../../firmware/2026-12-25-0x01/app_without_flash.h) | 18 KiB，`0x08001000–0x080057FF` | 保留最后 2 KiB |
| [app_with_flash.h](../../firmware/2026-12-25-0x01/app_with_flash.h) | 20 KiB，`0x08001000–0x08005FFF` | 此版本用户区全为 `0xFF`，会清空已有数据 |

1. 按[串口控制协议](../../protocol/M5StopWatch-BSCN-Base-UART-Protocol-CN_V1.0.md)发送 `A5 FE 00 FE`，收到 `5A FE 00 FE` 后，APP 跳转至 IAP。
2. 在 IAP 启动后 300 ms 内发送单字节 `0x99`，收到 `0x00` 后立即发送 START：`AA 10 00 CRC32_BE 55`。
3. 从 `0x08001000` 开始按地址连续发送，每帧为 `AA TYPE ADDRESS_BE PAYLOAD_128 CRC32_BE 55`。地址为 4 字节大端值。普通页用 DATA（`0x01`），最后一页用 END（`0x02`）。接收阶段超时为 30 秒。
4. 每帧等待单字节应答，`0x00` 表示成功。END 成功后设备复位；若 END 应答丢失，先检查设备状态再决定是否重新升级。

帧 CRC 使用 CRC-32/MPEG-2，从 TYPE 算至有效载荷末尾，不含包头及包尾。不足 4 字节时在末尾补零，按大端 32 位字送入硬件 CRC。APP 镜像另有独立校验：对 `0x08001000–0x080057FB` 计算 CRC，结果按小端存放在 `0x080057FC`。

构建方法见[仓库首页](../../README.md#build)。
