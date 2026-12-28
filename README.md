# CrowPanel Advanced 9" Wi-Fi scanner

Lists every 2.4 GHz Wi-Fi network in range with its channel and signal strength,
strongest first, rescanning every few seconds. Tap a network for its radio
details, or the gear to change the time between scans. Built with ESP-IDF v6.1 and
LVGL 9 for the Elecrow CrowPanel Advanced 9" (ESP32-P4, 1024x600 touch).

Configured for **hardware V1.2 with ESP32-P4 rev v1.3**.

## Back up the factory demo (once, before the first flash)

Flashing replaces the demo that shipped on the board. To keep a copy, in an
ESP-IDF PowerShell terminal:

```powershell
mkdir backup
python -m esptool --port COM6 -b 460800 read-flash 0 0x1000000 backup/factory.bin
# to restore it later:
python -m esptool --port COM6 -b 460800 write-flash 0 backup/factory.bin
```

## Build and run

Connect the USB port marked UART (it appears as "USB-SERIAL CH340K").

```powershell
. C:\Espressif\tools\Microsoft.v6.1.1.PowerShell_profile.ps1
idf.py build
idf.py -p COM6 flash monitor    # Ctrl+] exits the monitor
```

In VS Code, the ESP-IDF extension's build/flash/monitor buttons do the same.

## Layout

| Path | What it is |
|---|---|
| `main/main.c` | Start-up and the scan loop (`SCAN_INTERVAL_S` is the default interval) |
| `main/wifi_scanner.c` | Starts the radio and scans |
| `main/wifi_screen.c` | The network list UI |
| `main/network_panel.c` | The details pop-up shown when a network is tapped |
| `main/spectrum_view.c` | The 2.4 GHz band view, drawn from scan results |
| `main/settings_dialog.c` | The Settings dialog: time between scans |
| `main/settings_store.c` | Saves the settings in flash |
| `main/signal_bar.c` | The signal bar and its colour thresholds |
| `components/crowpanel_p4/` | Board support: power, display, touch, backlight, LVGL |
| `components/crowpanel_p4/include/crowpanel_pins.h` | Pin map, including peripherals not used yet |
| `sdkconfig.defaults` | Project settings. Delete `sdkconfig` after editing it |
| `partitions.csv` | 8 MB app, ~8 MB `storage` partition (reserved, not mounted) |

See the [code guide](docs/code-guide.md) for how each file works.

## Good to know

- **Chip revision:** firmware for P4 chips below v3.0 and for v3.0+ is not
  interchangeable. For a hardware V2.0 board, remove the two
  `ESP32P4_*REV*` lines from `sdkconfig.defaults`, delete `sdkconfig`, and check
  the pin map (audio differs on V2.0).
- **LVGL locking:** outside LVGL callbacks, wrap `lv_*()` calls in
  `lvgl_port_lock(0)` / `lvgl_port_unlock()`.
- **Wrong colours** (red/blue scrambled): set `.flags.swap_bytes = true` in
  `lvgl_init()`. Elecrow's own example sets it; this project follows the P4's
  native byte order.
- **Wi-Fi** runs on a separate ESP32-C6, reached over SDIO with `esp_hosted`. It
  is 2.4 GHz only. The pins in `sdkconfig.defaults` are for hardware V1.2;
  `esp_hosted`'s defaults do not match this board.
- **"Version mismatch" at boot:** the C6 runs firmware 2.12.0, slightly older
  than the 2.13 host driver. Scanning works regardless. Elecrow's repository has
  a C6 upgrade guide.
- **Internal RAM:** `esp_hosted` allocates its buffers before `app_main()`, from
  a small part of internal RAM, with about 20 KB to spare. Mark large static
  tables `EXT_RAM_BSS_ATTR` to put them in PSRAM. If the board restarts in a loop
  with "failed to allocate memory" or "mempool create failed", this is why.

## References

- [Elecrow 9" repository](https://github.com/Elecrow-RD/CrowPanel-Advanced-9inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen) (schematics, examples)
- [Elecrow 9" wiki](https://elecrow.com/wiki/CrowPanel_Advanced_9inch_ESP32-P4_HMI_AI_Display_1024x600_IPS.html)
