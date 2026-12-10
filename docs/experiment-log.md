# IRIS-TV experiment log

Labels: **CONFIRMED** (we saw it happen) · **VERIFIED IN SOURCE** (found in firmware/code, not yet tested by us) · **DEDUCTION** · **SPECULATION**

## Done
| Date | Experiment | Result |
|---|---|---|
| 12-01 | Full eMMC partition backup via MBoot `fatwrite` to USB | CONFIRMED, CRC32-checked |
| 12-02 | UART via ESP32-S3 (CH343, COM4, 115200 8N1) | CONFIRMED both directions after RX wire fix (12-03 19:59) |
| 12-03 | `panel_init` + `bootlogo` from MBoot prompt | CONFIRMED, IRIS logo shown |
| 12-03 | `avbShowStatus` | Shows a JPEG only, no real check. MBoot still alive afterwards. CONFIRMED |
| 12-03 | `printenv devicestate` | `lock` (env text copy) |
| 12-03 | `avbab dump` | RPMB `device_state=0`, all rollback indexes 0. Lock state UNRESOLVED (0 = unlock per help text, or never provisioned) |
| 12-03 | `run bootcmd` | Fails: partition `boot` doesn't exist (A/B: boot_a/boot_b). `bootcmd` is stale |
| 12-03 | Manual `mmc read.p boot_a` + `bootm` | Data abort in MBoot (r0 = 0x9AA337EC, outside RAM). Manual path unusable as-is |
| 12-03 | Install arm-none-eabi-gcc 13.3.0 (MSYS2) | CONFIRMED |
| 12-03 | Build m0 (`return 42`) | 8 bytes: `e3a0002a mov r0,#42` / `e12fff1e bx lr` at 0x25000000 |
| 12-04 | Find UART registers in MBoot disassembly | THR 0x1F201300, LSR 0x1F201328 — VERIFIED IN SOURCE |
| 12-04 | Decode boot_a device tree | GIC 0x16001000/0x16002000, timer 12 MHz, PSCI via smc — VERIFIED IN SOURCE |
| 12-04 | Copy m0 to USB stick IRISBKP as M0.BIN | SHA-256 matches PC copy |

## Next
1. m0 on the TV: `usb start 2` → `fatload` → `md.l` check → `go` → expect `rc = 0x2A`
2. m1: UART output from our own code
3. RAM scanner to locate the framebuffer
4. Read MIDR to identify the real CPU core (A55? unverified)

## Open questions
- Real AVB lock state (RPMB vs env)
- Framebuffer address and pixel format (YUV422 vs ARGB)
- CPU core type (device tree only says generic armv8)
- Is 0x25000000 safe for long-running code? (DEDUCTION: it's free when MBoot loads the kernel)
