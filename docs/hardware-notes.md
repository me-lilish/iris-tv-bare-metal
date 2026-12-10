# MT5867 hardware notes (verified from our own backup)

Sources: `boot_a.img` → device tree (DT table entry 0); `MBOOT.img` disassembly.
Tools: `arm-none-eabi-objdump -D -b binary -m arm --start-address=0x... --stop-address=0x... MBOOT.img`

## UART (debug console, the one on the ESP32 wires)

Found in MBoot's own serial driver at file offset 0xD4F60 (putc), 0xD4FDC (getc), 0xD4FFC (tstc).

| Register | Address | Use |
|---|---|---|
| THR / RBR (data) | `0x1F201300` | write = send a byte, read = receive a byte |
| LSR (line status) | `0x1F201328` | bit 0 = byte received (Data Ready), bit 5 = transmit holding register empty, bit 6 = transmitter completely empty |

- This is a standard 16550 UART, with each register spaced 8 bytes apart (16550 register number × 8). LSR is register 5, so 5 × 8 = 0x28.
- MBoot accesses them as 32-bit words (`ldr`/`str`).

MBoot's putc, translated:
```
loop:  r2 = *(0x1F201328)           // read LSR
       if ((r2 & 0x60) != 0x60) goto loop   // wait until transmitter empty
       *(0x1F201300) = r0           // write the character
       return
```
Also: before every `\n`, MBoot's character-print function first sends `\r`.

MBoot's getc: wait until `LSR & 1`, then read the data register and keep the low 8 bits (`uxtb`).

## CPU / interrupts / timer (device tree)

- 4 cores, `compatible = "arm,armv8"`, running 32-bit. MPIDR values 0x000, 0x100, 0x200, 0x300.
- Other cores are started with **PSCI over `smc`**: cpu_on = `0x84000003`, cpu_off = `0x84000002`, cpu_suspend = `0x84000001`.
- **GIC** (interrupt controller), `arm,cortex-a15-gic` (GICv2): distributor `0x16001000` (size 0x1000), CPU interface `0x16002000` (size 0x4000).
- **Arch timer** (generic timer): 12 MHz (`clock-frequency = 0xb71b00`). PPIs 13, 14, 11, 10. The MStar "timer-workaround" compatible string means there's a quirk to check later.
- UART interrupts exist (`int_uart0`, `int_uart1`), but their numbers come later.

## Memory

- RAM visible to MBoot: 0x20000000 to 0x297FFFFF (bdinfo). MBoot code itself runs near 0x28D00000, so **don't load anything above about 0x28000000**.
- Our load address 0x25000000 is confirmed safe: MBoot's own `bootcmd` loads the kernel there.
- Linux reserved-memory CMA pools at 0x2A400000, 0x43C00000, 0x44C00000. These are outside MBoot's range and Linux-only.

## Display (still open)

- `MI_BOOTLOGO_BUF_ADR=0x22170000` holds random data, so it's **not** the framebuffer.
- `MI_GOP_GWIN_RB_ADR=0x23200000` is a candidate, but its LEN is 0, so it's unverified.
- The JPEG decoder (JPD) often outputs **YUV422** (YUYV), not ARGB. In YUYV, white is about `EB80EB80` or `FF80FF80` per 2 pixels.
- Plan: once milestone 1 (UART print) works, write a bare-metal **RAM scanner**. It runs on the TV at full CPU speed and prints regions full of "white-ish" words. That's thousands of times faster than `md` over serial.

## Boot facts

- `bootcmd` is stale (it names partition `boot`, which doesn't exist). The real boot goes through the A/B + AVB code.
- A manual `mmc read.p ... boot_a` + `bootm` → data abort inside MBoot.
- RPMB `device_state=0` (help text says 0 = unlock), but env says `devicestate=lock`. Unproven.
- boot_a.img: header v2, kernel 9098584 bytes (compressed zImage), ramdisk 13663616 bytes, DTB 42018 bytes at load address 0x22108000.
