# Risk and recovery

## 1. What protects us today

| Asset | Protection | Verified? |
|---|---|---|
| Every eMMC partition (MBOOT, MBOOTBAK, MBOOT_b, boot_a/b, super, tvconfig, factory, eeprom, demura, tvcertificate, project_id, …) | Full dump in `Desktop\IRIS-TV-backup-2026-12-01\partitions` + `raw-files`, `SHA256SUMS.txt`, per-chunk CRC32 done by MBoot during the dump | OBSERVED IN EXISTING LOG (CRC lines in `mboot-info.log`). Re-check SHA256 before any restore |
| eMMC boot areas (`emmc_boot1/2.img`) | dumped | as above |
| RPMB (AVB state, keys) | **Not dumpable/restorable by us.** Writes need OP-TEE's key | — |
| MBoot itself | three copies on eMMC (MBOOT, MBOOT_b = A/B "Select mboot B", MBOOTBAK) | The boot log shows "Select mboot B." |

**Restore path (only while MBoot still boots):** `fatload usb 0:1 0x25000000 <FILE>` → `mmc write.p 0x25000000 <partition> <size>`. That's a persistent write, so it needs explicit approval every time.
**If MBoot itself is destroyed there is NO restore path with our tools**: no documented MT5867 USB-download/ISP mode is known to us, and no eMMC direct-access hardware is available. So: **never write MBOOT, MBOOT_b, MBOOTBAK, emmc_boot1/2, optee, armfw, RPMB.**

## 2. Hardware risks

| Risk | Evidence | Severity | Mitigation |
|---|---|---|---|
| **TX-line contention between TV and ESP32.** `UART-BACKUP-GUIDE.md`: "TV TX → board `TX` (GPIO43)". GPIO43 is the ESP32-S3's own UART0 TX output. While COM4 is open, RTS holds the ESP32 in reset, so its pins float. When COM4 closes, the ESP32 boots and **drives GPIO43** while the TV also drives the same wire. The guide also notes the demo firmware "talks over the TV's console". | INFERRED from the wiring guide + the observed demo-firmware chatter | Medium: two push-pull outputs fighting; current is limited only by the drivers. Each event is short, but it repeats every time the console is closed | **Cheapest fix: a permanent jumper from the board's EN/RST pin to GND**, which keeps the ESP32 permanently in reset (the CH343 still works). Alternative: a 1 kΩ resistor in series in the TV-TX wire. Until then: keep `tvd.ps1`/`tv-console.ps1` open while the TV is on, and close the console only after the TV is off |
| **Intermittent PC→TV (RX) contact.** Failed on 12-03 (fixed by reseating) and again on 12-05 09:50/09:51 (`UART BUS OFF`) | OBSERVED IN EXISTING LOG | Blocks all work | Solder the wire, or use a proper header/Dupont with a strain relief. Test with the ESP32 loopback script before closing the TV case |
| Mains inside the TV | — | High | The TV must be unplugged when you touch the board. Never touch the power board |
| 3.3 V UART only | guide | — | Never connect the 3V3/5V pins of the ESP32 board to the TV |

## 3. Software risks, by operation

| Operation | Persistent? | Worst case | Rule |
|---|---|---|---|
| `md`, `printenv`, `bdinfo`, `help`, `fatls`, `crc32` on DRAM | no | none | free |
| `md` on MMIO (0x1Fxxxxxx, 0x16xxxxxx) | no | read side effects (e.g. reading the UART data register consumes a byte) | only on registers whose semantics we know |
| `fatload` / `loady` / `mw` into 0x25000000–0x25FFFFFF | no (RAM) | overwrites MBoot data if the range is wrong → crash → power cycle | stay in the scratch window (MBoot relocates near 0x28D00000) |
| `go <addr>` | no | crash → MBoot abort dump → power cycle. **`go` does no cache maintenance** (MBOOT.img 0xB562C) | run only reviewed code; use TRAMP.BIN for CPU-written code |
| Our code writing MMIO | no (unless the device stores state) | wrong register → hang, odd display, or with the wrong peripheral (eMMC, SPI, eFuse!) permanent damage | write only registers whose identity is confirmed. **Never touch the eFuse, eMMC or SPI-flash controllers** |
| `panel_init` / `bootlogo` | no | none observed | ok |
| `du` | no | **turns the UART off until power cycle** | never |
| `saveenv`, `setenv` + save, `env default` | **yes** | boot misconfiguration | approval required |
| `mmc write`, `mmc erase`, `fatwrite` to eMMC, `ustar`/`mstar`/`custar`/`usb_auto_upgrade`, `createMbootBak` | **yes** | brick | approval required; never on MBoot partitions |
| `avbab set_device_state`, `avbab set_active`, `avbab disable-verity` | **yes** (RPMB/misc) | AVB state change, possible userdata wipe, boot failure | approval required, after reading its code |
| `bootm` of a manual image | no | data abort (seen 12-03) | understand the A/B path first |
| Normal power-on | **yes, by MBoot itself**: "model.info not find !! Clean model_info env / Writing to MMC(0)… 128 blocks written" on **every** boot | existing vendor behaviour, not ours | note only |

## 4. Recovery procedures

1. **MBoot hangs or crashes after `go`:** unplug the TV, wait 10 s, start `tvd.ps1` (or `tv-console.ps1 -SpamEnter 30`), plug it back in. Code lives in RAM only, so nothing persists.
2. **TV boots to Android when we wanted the prompt:** same thing. Check the RX wire first if it happens twice.
3. **Accidental `du`:** power cycle.
4. **A persistent change gone wrong (future):** restore the affected partition from the backup via MBoot `mmc write.p`, after verifying its SHA-256. Only possible while MBoot works.
5. **Before the first persistent write of the project:** re-verify all backup hashes, and keep a second copy of the backup on another disk (E: has 283 GB free).
