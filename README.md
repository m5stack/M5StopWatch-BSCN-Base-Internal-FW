# M5StopWatch BSCN Base Internal Firmware

**SKU: A192**

## Overview

The PY32L020 on the M5StopWatch BSCN Base controls camera and TF card power, manages the LoRa power supply, RF switch and reset line, and detects card insertion. The host communicates over a single half-duplex UART line on PA3 (115200 baud, 8N1, open-drain with a pull-up).

To read the application version, send `A5 FF 00 FF` and release the line. Firmware `0x01` replies with `5A FF 01 00`. The IAP bootloader uses the same line with a separate update protocol.

## Repository Contents

- [code/StopWatch_BSCN_Base_APP](code/StopWatch_BSCN_Base_APP): application firmware and UART command handlers.
- [code/StopWatch_BSCN_Base_IAP](code/StopWatch_BSCN_Base_IAP): bootloader, Flash layout and serial update instructions.
- [firmware/2026-12-25-0x01](firmware/2026-12-25-0x01): full BIN and Intel HEX images, bootloader header and two application update headers.
- [protocol](protocol): UART control protocol in English and Chinese.

## Related Links

- [A192 M5StopWatch BSCN Base Document & Datasheet](https://docs.m5stack.com/en/products/sku/A192)
- [UART Control Protocol](protocol/M5StopWatch-BSCN-Base-UART-Protocol-EN_V1.0.md)
- [串口控制协议（中文）](protocol/M5StopWatch-BSCN-Base-UART-Protocol-CN_V1.0.md)
- [Firmware v0x01 (Intel HEX)](firmware/2026-12-25-0x01/A192-StopWatch-BSCN-Base-PY32L020-TAO-0x01-20261225_0x8000000.hex)
- [Firmware v0x01 (merged BIN)](firmware/2026-12-25-0x01/bootloader_app_merge.bin)

For initial programming, use the Intel HEX file or write the merged BIN at `0x08000000`. Both images include the bootloader, application and user area. For an update that preserves user data, use [app_without_flash.h](firmware/2026-12-25-0x01/app_without_flash.h) with the [IAP protocol](code/StopWatch_BSCN_Base_IAP/README.md).

## Build

Install CMake 3.22 or later, Ninja and the Arm GNU Toolchain with newlib-nano. Check `TOOLCHAIN_PREFIX` in each project's `cmake/gcc-arm-none-eabi.cmake` against your local installation. From the repository root, build each project independently:

```sh
(cd code/StopWatch_BSCN_Base_IAP && cmake --preset Release && cmake --build --preset Release)
(cd code/StopWatch_BSCN_Base_APP && cmake --preset Release && cmake --build --preset Release)
```

Each project writes its own `PY32L020.elf`, `.hex` and `.bin` to `build/Release/`. These are individual build outputs. The bootloader requires a packaged APP with a valid CRC at `0x080057FC`.

## License

- [MIT](LICENSE)
