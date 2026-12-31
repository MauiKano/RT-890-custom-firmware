# Radtel RT-890 (PCB 2.1Q / GC9106) — Swiss REGA Notfunk Firmware

Custom firmware build based on **[M7OCM](https://github.com/M7OCM/mono890) Evolution-X (`PCB 2.1Q` / GalaxyCore `GC9106`)** for the early-2026 Radtel RT-890 (`AT32F421C8T7`), adding dedicated **Swiss REGA Notfunk (E-Kanal)** emergency and test calling (`161.300 MHz`, `123.0 Hz` CTCSS, ZVEI-1 5-tone selective call).

---

## Features Added

### 1. Swiss REGA Notfunk Module (`app/rega.c`, `app/rega.h`)
* **Frequency:** `161.300 MHz` (`16130000` in 10 Hz units), Narrow FM (`12.5 kHz`), High TX Power.
* **Sub-Audio Tone:** `123.0 Hz` CTCSS (`CODE_TYPE_CTCSS`, `1230`) on TX for REGA mountain repeater access, with RX CTCSS temporarily disabled after transmission to hear repeater acknowledgements.
* **ZVEI-1 5-Tone Sequences (`70 ms` per tone, `400 ms` CTCSS carrier lead-in, `200 ms` carrier tail):**
  * **Emergency Call (`Notruf` — `21414`):** `1160 – 1060 – 1400 – 1060 – 1400 Hz`
  * **Test Call (`Testruf` — `21301`):** `1160 – 1060 – 1270 – 2400 – 1060 Hz`
* **Operational Behavior:**
  * Saves the active VFO configuration and TX lock flags (`bFLock`, `TxProhibit`), temporarily enables TX on `161.300 MHz`, transmits the selected ZVEI-1 sequence with local speaker sidetone, listens on `161.300 MHz` RX for **6 seconds** for repeater confirmation, and restores the previous VFO state automatically.

### 2. Programmable Key Actions (`task/keyaction.h`, `task/keyaction.c`, `ui/menu.c`)
* Added two selectable actions to the **Key Assignments** menu (assignable to Side Key 1/2 Long-Press or numeric Long-Press keys):
  * `REGA Notruf ` (`ACTION_REGA_EMERGENCY`)
  * `REGA Testruf` (`ACTION_REGA_TEST`)

### 3. Build & Flash Size Configuration (`Makefile`)
* Enabled `ENABLE_REGA ?= 1` (`OBJS += app/rega.o`).
* Enabled Link-Time Optimization (`ENABLE_LTO ?= 1`) and disabled unused US weather alerts (`ENABLE_NOAA ?= 0`) so GCC `13.2.1` fits cleanly within the `60,416`-byte (`0x08001400`–`0x0800FFFF`) bootloader flash limit.

---

## Modified & Added Files

| File | Description |
| :--- | :--- |
| `app/rega.h` | Function declarations for `REGA_TriggerEmergency()`, `REGA_TriggerTest()`, and `REGA_TransmitZvei()`. |
| `app/rega.c` | Core `161.300 MHz` TX/RX switching, `123.0 Hz` CTCSS setup, ZVEI-1 tone generation, and 6-second RX listen window. |
| `task/keyaction.h` | Added `ACTION_REGA_EMERGENCY` and `ACTION_REGA_TEST` to `Action_t`. |
| `task/keyaction.c` | Wired `ACTION_REGA_EMERGENCY` and `ACTION_REGA_TEST` in `KeypressAction()`. |
| `ui/menu.c` | Added `"REGA Notruf "` and `"REGA Testruf"` labels to `UI_DrawActions()`. |
| `Makefile` | Added `ENABLE_REGA ?= 1`, `ENABLE_LTO ?= 1`, and `ENABLE_NOAA ?= 0`. |

---

## Building & Flashing

### Prerequisites
* `arm-none-eabi-gcc` toolchain
* `rt890-flash-go` (or `rt890-flash-c`) connected via K1 programming cable (`/dev/ttyUSB0`)

### Compile
```bash
make clean && make
```
Verify the binary fits within the `60,416`-byte bootloader boundary (`text + data <= 60416`):
```bash
arm-none-eabi-size firmware
```

### Flash to RT-890
1. Turn the radio **OFF**, hold **both side buttons below PTT**, and turn the power knob **ON** until the solid green bootloader LED lights up. [rt890-flash-go](https://github.com/shadowroot2/rt890-flash-go.git) or [rt-890-flash-c](https://github.com/MauiKano/rt890-flash)
2. Flash `firmware.bin`:
   ```bash
   bin/rt890-flash-go -890 -p /dev/ttyUSB0 -fw firmware.bin
   ```
3. Unplug the programming cable and power-cycle the radio.

---

## Hardware & SPI Flash Recovery Notes (PCB 2.1Q / GC9106)

If a wrong firmware update (such as an older `PCB 2.1` ST7735S updater instead of `PCB 2.1Q` GC9106) corrupts the external 4 MB SPI flash or leaves the radio dark with **both the green LED and a dim red LED lit**, use the recovery steps below.

### 1. Hardware Revision Warning (`PCB 2.1Q` vs. `PCB 2.1`)
* Early-2026 RT-890 units use **`PCB 2.1Q`** with a **GalaxyCore `GC9106`** display controller rather than the older `ST7735S`.
* Flashing pre-2026 `PCB 2.1` / `legacy` firmware leaves the display completely black (`PA5` panel power / GC9106 init mismatch). Always build from a **`PCB 2.1Q` (`GC9106`)** source tree.

### 2. Fixing the Green + Dim Red LED Boot Freeze (`0x3BF000` Calibration Magic `0x9A`)
* **Symptom:** On boot, `SETTINGS_LoadCalibration()` in `radio/settings.c` reads `0x3BF000` from external SPI flash and checks `gCalibration._0x00 == 0x9A`. If sector `0x3BF000` was overwritten or erased, the firmware turns on **both `BOARD_GPIOA_LED_RED` (`PA13`) and `BOARD_GPIOA_LED_GREEN` (`PA14`)** and halts in an infinite `while (1)` loop before enabling the LCD backlight (`PA5`).
* **Recovery:**
  1. Temporarily bypass the `while (1)` trap in `radio/settings.c` (`if (gCalibration._0x00 != 0x9A) { gCalibration._0x00 = 0x9A; }`) or perform a one-time `SFLASH_Update()` of your 32-byte factory calibration header (`0x9A ...`) to `0x3BF000` and `0x3C0000`.
  2. Once `0x3BF000` starts with `0x9A` again on the physical SPI chip, unmodified `PCB 2.1Q` builds boot normally without any source workaround.

### 3. Fixing Distorted Menu Fonts (`0x31A000` External Font Table)
* **Symptom:** VFO digits render sharply (from embedded MCU flash fonts), while Menu strings (`UI_DrawString()`) appear vertically shifted or garbled because the external 8x16 ASCII font table at `0x31A000`–`0x31BFFF` in SPI flash was overwritten.
* **Why Full SPI Restore Tools May Skip It:** Standard serial restore commands often stop early or skip resource pages unless addressed directly via UART command `0x43` (`Page = 0x31A`, `Count = 2` pages = `8,192` bytes).
* **Recovery Script (Run in Normal Mode on the VFO Screen):**
  ```bash
  python3 -c '
  import serial, time

  PORT = "/dev/ttyUSB0"
  BACKUP = "spi/myfirmware_backup_27122026.bin"
  OFFSET = 0x31A000
  SIZE   = 0x2000  # 2 pages = 8192 bytes (64 blocks of 128 bytes)

  data = open(BACKUP, "rb").read()
  font_data = data[OFFSET : OFFSET + SIZE]

  ser = serial.Serial(PORT, 115200, timeout=1.0)
  time.sleep(0.2)
  ser.reset_input_buffer()

  for block in range(SIZE // 128):
      chunk = font_data[block * 128 : (block + 1) * 128]
      pkt = bytearray([0x43, (block >> 8) & 0xFF, block & 0xFF]) + chunk
      pkt.append(sum(pkt) & 0xFF)
      ser.write(pkt)
      if ser.read(1) != b"\x06":
          raise RuntimeError(f"Block {block} failed")

  ser.close()
  print("Restored 0x31A000..0x31BFFF successfully!")
  '
  ```

### 4. Restoring Audio Settings & Channels (`0x3C1000`–`0x3CAFFF`)
* If key beeps or saved channels are missing after SPI corruption, restore `Page 0x3C1` (`10` pages = `40,960` bytes) from your factory SPI backup using UART command `0x49` with the same 128-byte block structure, then unplug the K1 cable (which otherwise routes audio to the external speaker jack) and power-cycle the radio.

### 5. Restoring Boot Logo (`0x3B5000`) & Settings/Channels (`0x3C1000`)
* **Boot Logo (`0x3B5000`–`0x3BEFFF`, 10 pages = 40,960 bytes):** If the startup logo appears wrapped or garbled, restore `Page 0x3B5` from your factory SPI backup using **UART Command `0x47`** (with `OFFSET = 0x3B5000`, `SIZE = 0x00A000`, and packet header `0x47`). This erases `0x3B5000`–`0x3BEFFF` without touching calibration at `0x3BF000`.
* **Audio Settings & Channels (`0x3C1000`–`0x3CAFFF`, 10 pages = 40,960 bytes):** Restore `Page 0x3C1` using **UART Command `0x49`** (`OFFSET = 0x3C1000`, `SIZE = 0x00A000`), then unplug the K1 cable and power-cycle the radio.

### 6. Restoring Fonts (`0x31A000`), Boot Logo (`0x3B5000`), Settings (`0x3C1000`), and Voice Prompts
Standard serial restore tools often stop early or skip resource pages unless addressed directly via the specific UART commands in `app/uart.c` while the radio is booted on the VFO screen (Normal Mode):

| UART Cmd | Start Page | Pages | Byte Range | Size | Contents |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x40` | `0x000` | `0x2D0` (`720`) | `0x000000`–`0x2CFFFF` | `2,949,120` B | Voice prompts / resources part 1 *(allow ~35 s erase timeout on block 0)* |
| `0x41` | `0x2D0` | `0x028` (`40`) | `0x2D0000`–`0x2F7FFF` | `163,840` B | Voice prompts part 2 |
| `0x42` | `0x2F8` | `0x022` (`34`) | `0x2F8000`–`0x319FFF` | `139,264` B | Voice prompts / glyphs part 3 |
| `0x43` | `0x31A` | `0x002` (`2`) | `0x31A000`–`0x31BFFF` | `8,192` B | **External 8x16 Menu ASCII font table** |
| `0x4C` | `0x31C` | `0x099` (`153`) | `0x31C000`–`0x3B4FFF` | `626,688` B | Voice prompts part 4 |
| `0x47` | `0x3B5` | `0x00A` (`10`) | `0x3B5000`–`0x3BEFFF` | `40,960` B | **Startup boot logo** (safe: stops right before `0x3BF000` calibration) |
| `0x49` | `0x3C1` | `0x00A` (`10`) | `0x3C1000`–`0x3CAFFF` | `40,960` B | **Audio settings, DTMF & memory channels** |

Each 128-byte packet uses the format: `[CMD, block_hi, block_lo, 128_data_bytes..., checksum_8bit]`, waiting for `0x06` (`ACK`) after each block. Unplug the K1 cable before testing speaker audio so the external jack switch does not mute the internal loudspeaker.

---

## Usage & Safety Notes
* **Assigning Keys:** Open **Menu -> Key Assignments** (e.g., `Side Key 2 LP` or `Key 8 LP` / `Key 9 LP`) and assign `REGA Testruf` and `REGA Notruf`.
* **Frequency Compliance:** `161.300 MHz` is an active Swiss emergency frequency monitored by REGA. Use a **50 Ω dummy load** for bench testing and reserve over-the-air `Notruf` (`21414`) transmissions strictly for genuine emergencies.

