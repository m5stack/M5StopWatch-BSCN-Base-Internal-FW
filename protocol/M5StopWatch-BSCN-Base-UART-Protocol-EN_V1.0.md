# M5StopWatch BSCN Base UART Control Protocol (Firmware `0x01`)

[中文](M5StopWatch-BSCN-Base-UART-Protocol-CN_V1.0.md)

## Bus and framing

PA3 (USART1_TX) is a single-wire, half-duplex UART at **115200 baud, 8N1**. Use open-drain signaling with a pull-up. The host must release the line after each request. The PY32 switches direction after about 1–2 ms. Allow another 1.4 ms for a 16-byte UID reply, plus timing margin. Wait for the reply or a timeout before sending another request.

| Direction | Byte 0 | Byte 1 | Byte 2 | Byte 3 |
| --- | --- | --- | --- | --- |
| Host to base | `A5` | CMD | DATA | (CMD + DATA) & 0xFF |
| Base to host | `5A` | CMD | RESULT | (CMD + RESULT) & 0xFF |

All examples use hexadecimal bytes. The checksum excludes the header. A successful UID read is the only longer reply. The receiver ignores bytes before the request header and collects four bytes by interrupt. There is no inter-byte timeout: a partial request can consume bytes from the next request. Invalid checksums and UART receive errors produce no reply. A missing reply does not prove that the command failed.

## Commands

| CMD | Pin | Operation | DATA | Successful RESULT |
| --- | --- | --- | --- | --- |
| `01` | PB3 | Set camera power | 0 or 1 | 0 |
| `02` | PB4 | Set LoRa RF switch | 0 or 1 | 0 |
| `03` | PB5 | Set LoRa power | 0 or 1 | 0 |
| `04` | PB0 | Set TF card power | 0 or 1 | 0 |
| `05` | PB3, PB4, PB5, PB0 | Replace all four outputs | 0x00–0x0F | 0 |
| `06` | PB1 | Reset LoRa | 1 | 0 (accepted) |
| `07` | PB2 | Read SD card detect | 0 | 0 absent (high), 1 inserted (low) |
| `08` | — | Read output mask | 0 | 0x00–0x0F |
| `E0` | — | Read 12-byte chip UID | 0 | Extended reply below |
| `FE` | — | Enter IAP bootloader | 0 | 0 |
| `FF` | — | Read firmware version | 0 | 0x01 |

For writes, 0 means off and 1 means on. At startup all four outputs are off: PB3, PB5 and PB0 are high (active low), and PB4 is low (active high). PB1 is high, leaving LoRa reset deasserted.

Commands `05` and `08` use bits 0–3 for camera power, LoRa RF switch, LoRa power and TF card power, respectively. Bits 4–7 must be zero. Writing `05` replaces every output: mask `05` enables the camera and LoRa supplies and disables the other two outputs. Mask `00` disables all; `0F` enables all.

## Results and examples

For control commands, `00` means success, `01` invalid DATA, `02` unsupported command and `03` LoRa reset busy. Rejected commands leave outputs unchanged. Reset drives PB1 low for 100 ms without blocking the main loop. Success acknowledges the start of that pulse. A second request during the pulse does not extend it. Successful reads return the requested value in place of a status code.

| Operation | Request | Example reply |
| --- | --- | --- |
| Enable LoRa power | `A5 03 01 04` | `5A 03 00 03` |
| Enable only camera and LoRa power | `A5 05 05 0A` | `5A 05 00 05` |
| Reset LoRa | `A5 06 01 07` | `5A 06 00 06` |
| Read card detect (inserted) | `A5 07 00 07` | `5A 07 01 08` |
| Read outputs (mask 05) | `A5 08 00 08` | `5A 08 05 0D` |
| Read version | `A5 FF 00 FF` | `5A FF 01 00` |

## Chip UID

Send `A5 E0 00 E0`. The 16-byte reply is `5A E0 00 UID0 UID1 ... UID11 SUM8`. The status is zero and the UID bytes appear in ascending memory order from `UID_BASE`. SUM8 is the low byte of the sum of CMD, status and all 12 UID bytes. Nonzero DATA returns only `5A E0 01 E1`.

## Bootloader entry

Send `A5 FE 00 FE`. With valid boot vectors, the APP finishes sending `5A FE 00 FE`, turns off switched outputs, releases LoRa reset and jumps to `0x08000000`. Invalid vectors return `5A FE 02 00` without jumping. Nonzero DATA returns a parameter error.

Within 300 ms of bootloader startup, send the single byte `99` and wait for `00`. Continue with the [IAP protocol](../code/StopWatch_BSCN_Base_IAP/README.md). If the window expires, the bootloader starts the APP only if it passes validation.
