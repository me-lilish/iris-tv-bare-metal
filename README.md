# IRIS TV bare metal — running my own code on an Android TV board (in progress)

I'm trying to take Android off an IRIS Android TV and run my own bare-metal code on its board (MStar/MediaTek **MT5867**, 4 ARM cores). There is **no public documentation** for this board, so everything here was found by probing the hardware, reading the bootloader, and testing step by step.

> Status: work in progress. This repo is my lab notebook — every result is labelled CONFIRMED (seen happen), VERIFIED IN SOURCE (found in firmware, not yet tested), DEDUCTION or SPECULATION.

## What I've done so far
- **Got a serial console:** wired an **ESP32-S3** to the board's UART debug pins and wrote a USB↔UART bridge (`firmware/esp32s3-uart-bridge/`) to talk to the bootloader (MBoot) at 115200 8N1.
- **Backed up the whole eMMC first** (every partition, CRC-checked) so the TV can always be recovered — see `docs/RISK_AND_RECOVERY.md`.
- **Drove the display from the bootloader:** `panel_init` + `bootlogo` shows the logo — the starting point for using the screen from my own code.
- **Found the UART registers by disassembling the bootloader** (16550-style UART at `0x1F201300`) and decoded the device tree (GIC interrupt controller, 12 MHz timer, PSCI) — see `docs/hardware-notes.md`.
- **Built my first bare-metal binary** (`bare-metal/m0`, returns 42) with an ARM cross-compiler and a linker script that loads it at a RAM address the bootloader itself uses safely.

## Next steps
1. Run `m0` on the TV and check the return value.
2. `m1`: print text over UART from my own code.
3. Write a RAM scanner to find the framebuffer, then draw on the screen.
4. Identify the exact CPU core.

## Tools
ESP32-S3 (Arduino), arm-none-eabi-gcc, objdump, PowerShell scripts for serial work.

## Files
| Path | What |
|---|---|
| `docs/experiment-log.md` | Every experiment, date and result |
| `docs/hardware-notes.md` | UART, CPU, interrupts, timer and memory map I found |
| `docs/RISK_AND_RECOVERY.md` | How I avoid bricking the TV |
| `firmware/esp32s3-uart-bridge/` | ESP32-S3 USB-to-UART bridge (Arduino sketch) |
| `bare-metal/` | Linker script, Makefile and my bare-metal programs (`m0/` = first test) |

*Firmware dumps are not published here.*
