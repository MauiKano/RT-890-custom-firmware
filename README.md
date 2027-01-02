# Radtel RT-890 (PCB 2.1Q / GC9106) — Swiss REGA Notfunk Firmware

Custom firmware build based on **[M7OCM](https://github.com) Evolution-X (`PCB 2.1Q` / GalaxyCore `GC9106`)** for the early-2026 Radtel RT-890 (`AT32F421C8T7`), adding dedicated **Swiss REGA Notfunk (E-Kanal)** emergency and test calling (`161.300 MHz`, `123.0 Hz` CTCSS, ZVEI-1 5-tone selective call).

---

## Features Added

### 1. Swiss REGA Notfunk Module (`app/rega.c`, `app/rega.h`)
* **Frequency:** `161.300 MHz` (`16130000` in 10 Hz units), Narrow FM (`12.5 kHz`), High TX Power.
* **Sub-Audio Tone:** `123.0 Hz` CTCSS (`CODE_TYPE_CTCSS`, `1230`) on TX for REGA mountain repeater access, with RX CTCSS disabled (`CODE_TYPE_OFF`) to hear repeater acknowledgements and operator voice immediately.
* **ZVEI-1 5-Tone Sequences (`70 ms` per tone, `400 ms` CTCSS carrier lead-in, `200 ms` carrier tail):**
  * **Emergency Call (`Notruf` — `21414`):** `1160 – 1060 – 1400 – 1060 – 1400 Hz`
  * **Test Call (`Testruf` — `21301`):** `1160 – 1060 – 1270 – 2400 – 1060 Hz`
* **Non-Destructive VFO Handoff & Immediate Voice QSO Readiness:**
  * Switches the active VFO to Frequency mode (`gSettings.WorkMode = 0`) before tuning `161.300 MHz` so saved Memory channels are never modified.
  * Unlocks TX (`bFLock = 0`, `TxProhibit = 0`), transmits the selected ZVEI-1 sequence with local speaker sidetone, and exits cleanly onto the **main VFO screen parked on `161.300 MHz` (`123.0 Hz` TX CTCSS, open RX)** so you can immediately press **PTT** for two-way voice communication with REGA.

### 2. Multi-Layer Accidental-Activation Protection (`app/rega.c`, `app/menu.c`, `task/keyaction.c`)
* **Immediate 3-Second Push-Button Confirmation (`ConfirmRegaCall()`):**
  * Whether triggered from a programmable long-press key or from the main menu, `REGA Notruf` and `REGA Testruf` immediately display a confirmation banner (**`CONFIRM NOTRUF?` / `PRESS MENU 3S`** or **`CONFIRM TESTRUF?` / `PRESS MENU 3S`**) as soon as the trigger fires.
  * Waits for the trigger key to be released, then requires an explicit **`MENU`** press within **3 seconds** to transmit. Pressing **`EXIT`**, any other key, or letting the 3-second window expire cancels safely and returns to the main screen without keying the transmitter.
* **Guarded Main Menu Entries (`Group 10: System`):**
  * Added **`REGA Notruf`** (`MENU_REGA_NOTRUF`) and **`REGA Testruf`** (`MENU_REGA_TESTRUF`) to the main menu with an `OFF` -> `ON` toggle (`Menu` -> scroll to `REGA Notruf` / `REGA Testruf` -> `MENU` -> `DOWN` to `ON` -> `MENU` -> `MENU` to confirm).
* **Programmable Key Actions:**
  * `REGA Notruf` (`ACTION_REGA_EMERGENCY`) and `REGA Testruf` (`ACTION_REGA_TEST`) are available in **Menu -> Key Assignments** (e.g., Side Key 1/2 LP or numeric LP keys) and remain fully protected by the 3-second `MENU` push-button confirmation gate.

### 3. Build & Flash Size Configuration (`Makefile`)
* Enabled `ENABLE_REGA ?= 1` (`OBJS += app/rega.o`).
* Enabled Link-Time Optimization (`ENABLE_LTO ?= 1`) and disabled unused US weather alerts (`ENABLE_NOAA ?= 0`) so GCC `13.2.1` fits cleanly within the `60,416`-byte (`0x08001400`–`0x0800FFFF`) bootloader flash limit.

---

## Modified & Added Files

| File | Description |
| :--- | :--- |
| `app/rega.h` | Function declarations for `REGA_TriggerEmergency()`, `REGA_TriggerTest()`, and `REGA_TransmitZvei()`. |
| `app/rega.c` | Immediate `ConfirmRegaCall()` 3-second `MENU` gate, `161.300 MHz` VFO tuning, `123.0 Hz` CTCSS setup, ZVEI-1 tone generation, and post-call handoff to `161.300 MHz` RX/TX. |
| `app/menu.h` | Added `MENU_REGA_NOTRUF` and `MENU_REGA_TESTRUF` menu IDs. |
| `app/menu.c` | Added `"REGA Notruf   "` and `"REGA Testruf  "` menu items with `UI_DrawToggle()` (`OFF` -> `ON`) confirmation and clean exit to `SCREEN_MAIN`. |
| `task/keyaction.h` | Added `ACTION_REGA_EMERGENCY` and `ACTION_REGA_TEST` to `Action_t`. |
| `task/keyaction.c` | Wired `ACTION_REGA_EMERGENCY` and `ACTION_REGA_TEST` in `KeypressAction()`. |
| `ui/menu.c` | Added `"REGA Notruf "` and `"REGA Testruf"` labels to `UI_DrawActions()`. |
| `Makefile` | Added `ENABLE_REGA ?= 1`, `ENABLE_LTO ?= 1`, and `ENABLE_NOAA ?= 0`. |

---

## Building & Flashing

### Prerequisites
* `arm-none-eabi-gcc` toolchain
* [MauiKano/multi-flash](https://github.com) connected via K1 programming cable (`/dev/ttyUSB0`)

### Compile
```bash
make clean && make
```
Verify the binary fits within the `60,416`-byte bootloader boundary (`text + data <= 60416`):
```bash
arm-none-eabi-size firmware
```

### Flash to RT-890
1. Turn the radio **OFF**, hold **both side buttons below PTT**, and turn the power knob **ON** until the solid green bootloader LED lights up.
2. Flash `firmware.bin`:
   ```bash
   multi-flash -890 -p /dev/ttyUSB0 -fw firmware.bin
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

### 3. Restoring Fonts (`0x31A000`), Boot Logo (`0x3B5000`), Settings (`0x3C1000`), and Voice Prompts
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

## Bench Verification with LimeSDR, SDRangel & `multimon-ng`

Because `161.300 MHz` (E-Kanal) is monitored nationwide by Swiss REGA mountain repeaters, always perform bench tests into a **50 Ω dummy load** using **`REGA Testruf` (`21301`)** rather than `Notruf` (`21414`).

1. **SDRangel + LimeSDR Receiver Setup:**
   * **Center Frequency (LO):** `161,250.000 kHz` (`161.250 MHz` — shifted `-50 kHz` off-center to avoid the zero-IF DC spike)
   * **Sample Rate:** `2000 kS/s`, **Decimation:** `16` (`125 kHz` baseband), **LPF:** `1.5 MHz`, **DC Removal:** Enabled, **RX Gain:** `5–15 dB`
   * **NFM Demodulator:** `Δf = +50,000 Hz` (`161.300 MHz`), `RFBW = 12.5 kHz`, `AFBW = 3.0 kHz`, `CTCSS = 123.0 Hz`, `300 Hz HPF` **ON**, `Volume = 35%–50%`
2. **Live ZVEI-1 Decoding via `multimon-ng` (Linux / PipeWire):**
   ```bash
   parec -d <your-audio-output-monitor> --rate=22050 --format=s16le --channels=1 --latency-msec=20 | multimon-ng -t raw -a ZVEI1 -
   ```
   Confirming **`REGA Testruf`** prints `ZVEI1: 21301`.

---

## Usage & Safety Notes
* **Triggering a REGA Call:**
  * **Via Long-Press Key:** Hold your assigned key until **`CONFIRM TESTRUF?`** / **`CONFIRM NOTRUF?`** appears -> release the key -> press **`MENU`** within 3 seconds.
  * **Via Guarded Menu:** Press **`Menu`** -> scroll to **`REGA Testruf`** or **`REGA Notruf`** -> press **`MENU`** -> press **`DOWN`** (`OFF` -> `ON`) -> press **`MENU`** -> press **`MENU`** within 3 seconds to confirm.
* **Voice Communication & Return:** After transmitting, the radio stays parked on **`161.300 MHz`** (`123.0 Hz` TX CTCSS, open RX) ready for PTT voice traffic. Short-press **`#`** whenever you want to return to Memory channel mode.

