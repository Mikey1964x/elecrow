# Code guide

How the source is organised, what each file does, and what to watch for when
changing it. For building, flashing and board notes, see the
[README](../README.md).

## Overview

The app scans for 2.4 GHz Wi-Fi networks and shows them on the touchscreen. It
has four views, stacked on one LVGL screen:

1. **Network list**: always present, strongest network first.
2. **Details panel**: opens over the list when a network is tapped.
3. **Spectrum view**: opens over the details panel from its Spectrum button.
4. **Settings dialog**: opens over the list from the gear button.

All are created at start-up. The last three are hidden until needed, and
opening or closing them only changes their hidden flag.

```mermaid
flowchart TD
    main[main.c] --> board[crowpanel_p4]
    main --> scanner[wifi_scanner]
    main --> screen[wifi_screen]
    main --> store[settings_store]
    screen --> panel[network_panel]
    screen --> spectrum[spectrum_view]
    screen --> settings[settings_dialog]
    screen --> bar[signal_bar]
    panel --> bar
    panel --> spectrum
```

### Start-up

`app_main()` runs these steps in order:

1. `settings_store_init()` starts NVS, and the saved scan interval is loaded.
2. `crowpanel_init()` starts the power rails, display, touch and LVGL.
3. `wifi_screen_create()` builds all the views.
4. `crowpanel_backlight_set()` turns on the backlight, now that there is
   something to show.
5. `wifi_scanner_init()` starts the radio.
6. The scan loop runs forever.

If step 1 fails, the default interval is used. If step 2 or 4 fails,
`ESP_ERROR_CHECK` restarts the board. If step 5 fails, the
error stays on the screen and `app_main()` returns without scanning.

### One scan

1. `wifi_scanner_scan()` fills an array of up to 64 `wifi_ap_record_t`, sorted
   strongest first.
2. `wifi_screen_update()` updates the list, then passes the same array to
   `network_panel_update()` and `spectrum_view_update()`.
3. The loop waits for the chosen interval, then repeats. Pressing OK in the
   settings dialog ends the wait early. The wait starts after the
   scan ends, so the time between updates is the scan time plus the interval.

Each view copies what it needs. None keeps a pointer to the array.

### Threads and the LVGL lock

Two tasks touch the UI:

- **The main task** runs `app_main()` and the scan loop. It must hold the lock
  (`lvgl_port_lock(0)` / `lvgl_port_unlock()`) around every UI call.
- **The LVGL task**, created by `esp_lvgl_port`, handles touch, events and
  drawing. It already holds the lock when it runs a callback, so the `on_*`
  functions do not take it.

Do not hold the lock during a scan. Scans block for seconds, and the screen
would freeze.

## Application: `main/`

### `main.c`

Start-up and the scan loop, as described above.

| Constant | Value | Meaning |
|---|---|---|
| `BRIGHTNESS` | 80 | Backlight, in percent |
| `SCAN_INTERVAL_S` | 3 | Seconds between scans, until the user chooses another value |

A failed scan shows its error as the status text. The list keeps its previous
contents and the loop tries again.

`on_interval()` runs in the LVGL task when the user changes the interval. It
stores the value and wakes the scan loop with a task notification. The loop then
saves it to flash before scanning. If the change is made during a scan, it is
saved as soon as that scan ends.

### `wifi_scanner.c`, `wifi_scanner.h`

The only files that call the Wi-Fi driver. The radio is on the ESP32-C6, but
`esp_wifi_remote` and `esp_hosted` let this code use the normal `esp_wifi_*`
functions.

| Function | Purpose |
|---|---|
| `wifi_scanner_init()` | Starts the network stack and the radio in station mode. Call once, after `settings_store_init()`. |
| `wifi_scanner_scan(records, &count)` | Scans all channels and blocks until done. Set `count` to the array's capacity first; it returns the number filled in. |
| `wifi_channel_mhz(channel)` | Centre frequency of a 2.4 GHz channel. Not valid for 5 GHz. |

- Hidden networks are left out.
- The app never connects to a network, and Wi-Fi settings are kept in RAM only.

### `wifi_screen.c`, `wifi_screen.h`

The network list, and the entry point to the whole UI.

| Function | Purpose |
|---|---|
| `wifi_screen_create(interval_s, on_interval)` | Builds the title, status text, gear button and list, then the other views. The arguments are passed to the settings dialog. |
| `wifi_screen_set_status(text)` | Sets the text at the top right. |
| `wifi_screen_update(records, count)` | Shows these networks in the order given and updates the other views. |

- `WIFI_SCREEN_MAX_NETWORKS` (64) sets the size of the scan array, the row table
  and the spectrum view's tables.
- **Only the list scrolls.** The title row is outside it. The scrollbar appears
  when the rows do not all fit.
- **Rows are reused.** Each row is created the first time it is needed, and
  spare rows are hidden rather than deleted. This keeps the scroll position
  across updates. If a scan finds fewer networks, the list is moved back so it is
  not left scrolled past its end.
- **Taps use the network that was pressed.** A scan can reorder the rows between
  pressing and releasing, so `on_row_pressed()` copies the network and
  `on_row_clicked()` opens that copy.

### `network_panel.c`, `network_panel.h`

The details panel for one network.

| Function | Purpose |
|---|---|
| `network_panel_create(screen)` | Builds the panel, hidden. |
| `network_panel_open(ap)` | Shows the panel for this network. |
| `network_panel_update(records, count)` | Refreshes the open network. Does nothing when closed. |

- The panel follows its network by BSSID (the access point's address), not by
  name, because several access points can share a name.
- If the network is missing from a scan, the last values stay and the note at
  the bottom says so.
- The dark backdrop covers the list. Tapping it closes the panel.
- `show()` fills in all the values. `security_name()`, `cipher_name()` and
  `quality_name()` turn driver values into text.

### `spectrum_view.c`, `spectrum_view.h`

A full-screen picture of the band, with each network drawn as a hump at its
frequency, width and strength.

| Function | Purpose |
|---|---|
| `spectrum_view_create(screen)` | Builds the view, hidden. |
| `spectrum_view_open(bssid, name)` | Shows the view with this access point highlighted. |
| `spectrum_view_update(records, count)` | Stores new results, and redraws if open. Call it for every scan, so the view has data when it opens. |

**This is an estimate, not a measurement.** The humps are drawn from scan
results, and their shape is only illustrative. Interference from anything other
than Wi-Fi is not shown.

- **Scale:** 2400 to 2484 MHz across, -100 to -20 dBm up. The `PLOT_*`, `MHZ_*`
  and `DBM_*` constants set the plot's size and range. Channel 14 falls on the
  right-hand edge and is not labelled.
- **Width:** a 20 MHz network is drawn 22 MHz wide. A 40 MHz network is drawn
  42 MHz wide and shifted 10 MHz towards its second channel.
- **Drawing:** `on_draw_plot()` draws the grid, then the humps from weakest to
  strongest, then the highlighted network on top. Names come last, and a name
  that would cover another is skipped.
- **Summary line:** `update_summary()` counts the networks whose frequency range
  overlaps the highlighted one. Other access points of the same Wi-Fi network
  are counted too.
- **Order matters:** the drawing order and the "strongest" figure both rely on
  results arriving strongest first.

### `settings_dialog.c`, `settings_dialog.h`

The Settings dialog, for choosing the time between scans.

| Function | Purpose |
|---|---|
| `settings_dialog_create(screen, interval_s, on_ok)` | Builds the dialog, hidden. |
| `settings_dialog_open()` | Shows it, starting from the value in use. |

- `on_ok` is called with the new value when OK is pressed. It runs in the LVGL
  task, so it must not block.
- `SETTINGS_INTERVAL_MIN_S` and `SETTINGS_INTERVAL_MAX_S` set the range, 1 to
  3600 seconds. Digits that would exceed it are ignored, and OK is disabled while
  the value is 0.
- The first digit typed replaces the value shown. Later digits are added to it.
- Holding + or - repeats the step.
- Only OK and CANCEL close the dialog. Tapping outside it does nothing.

### `settings_store.c`, `settings_store.h`

Keeps the scan interval in the `nvs` flash partition.

| Function | Purpose |
|---|---|
| `settings_store_init()` | Starts NVS. Call before the other two and before the radio starts. |
| `settings_store_load_interval(default_s)` | Returns the saved interval, or the default if none is saved or it is out of range. |
| `settings_store_save_interval(seconds)` | Saves the interval. Writes to flash, so do not call it from the LVGL task. |

If the NVS partition is full or from a newer format, it is erased and recreated,
and saved settings are lost.

### `signal_bar.c`, `signal_bar.h`

The coloured signal bar used by the list and the details panel.

| Function | Purpose |
|---|---|
| `signal_bar_create(parent, width, height)` | Creates a bar. Taps pass through to whatever is behind it. |
| `signal_bar_set(bar, rssi)` | Sets the length and colour from a signal strength in dBm. |

The bar is empty at -90 dBm and full at -30 dBm.

| Signal | Bar colour | Name in the details panel |
|---|---|---|
| -50 dBm or stronger | Green | Excellent |
| -60 to -51 dBm | Green | Good |
| -75 to -61 dBm | Yellow | Fair |
| Weaker than -75 dBm | Red | Weak |

The names come from `quality_name()` in `network_panel.c`. If you change a
threshold, check both files.

## Board support: `components/crowpanel_p4/`

Everything specific to the CrowPanel hardware, except the C6 wiring, which is
set in `sdkconfig.defaults`. It knows nothing about Wi-Fi, so it can be reused
in other projects for this board.

### `crowpanel_p4.c`, `crowpanel_p4.h`

| Function | Purpose |
|---|---|
| `crowpanel_init()` | Starts the hardware and LVGL. Leaves the backlight off. Call once. |
| `crowpanel_backlight_set(percent)` | Sets the backlight, 0 (off) to 100. |
| `crowpanel_i2c_bus()` | Returns the I2C bus shared by touch and the external connector. Call after `crowpanel_init()`. |

`crowpanel_init()` calls these in order:

| Step | What it sets up |
|---|---|
| `power_init()` | LDO3 at 2.5 V for the display link, LDO4 at 3.3 V for I2C and touch |
| `backlight_init()` | 30 kHz PWM on the backlight pin, off |
| `i2c_init()` | I2C port 0 |
| `display_init()` | EK79007 panel over 2-lane MIPI-DSI, RGB565, about 56 Hz |
| `touch_init()` | GT911 touch controller, trying both of its possible addresses |
| `lvgl_init()` | LVGL task, two 100-line draw buffers in PSRAM, and touch input |

Any failure is returned to the caller, except touch: without it the app logs a
warning and carries on as a display only.

### `crowpanel_pins.h`

The screen resolution and the pin map for **hardware V1.2**. Only the display,
touch and backlight pins are used. The rest are for reference and untested here.

The `CROWPANEL_PIN_C6_*` values are not used by the code either. To change the
C6 pins, edit the `CONFIG_ESP_HOSTED_*` lines in `sdkconfig.defaults`.

## Build files

| File | Purpose |
|---|---|
| `CMakeLists.txt` | Top-level project. `MINIMAL_BUILD` compiles only what `main` depends on. |
| `main/CMakeLists.txt` | Source files and dependencies of the app |
| `main/idf_component.yml` | Wi-Fi packages, `esp_hosted` and `esp_wifi_remote` |
| `components/crowpanel_p4/CMakeLists.txt` | Source file and dependencies of the board component |
| `components/crowpanel_p4/idf_component.yml` | Display, touch and LVGL packages |
| `dependencies.lock` | Exact package versions. Generated, do not edit. |
| `sdkconfig.defaults` | Project settings, with comments explaining the unusual ones |
| `partitions.csv` | Flash layout |

`managed_components/`, `build/` and `sdkconfig` are generated.

## Common changes

**Add a source file.** Add it to `SRCS` in `main/CMakeLists.txt`. If it uses a
new ESP-IDF component, add that to `PRIV_REQUIRES`.

**Add a field to the details panel.** In `network_panel.c`, add it to `field_t`,
`FIELD_NAMES` and `show()`. The nine existing rows fill the panel, so also
reduce the 38-pixel row spacing in `network_panel_create()`, or the new row will
overlap the note at the bottom.

**Add another view.** Follow `spectrum_view.c`: a `_create()` that builds it
hidden, an `_open()`, and an `_update()` if it needs scan results. Call them from
`wifi_screen.c`. Views created later appear on top.

**Change the colours.** Each UI file defines its own `COLOR_*` values, and some
are repeated. Search for the hex value across `main/`.

**Add a large static table.** Mark it `EXT_RAM_BSS_ATTR` to put it in PSRAM.
Internal RAM is tight, as the README explains.

**Use another font size.** Enable it in `sdkconfig.defaults`, as is done for
sizes 20 and 32. The built-in fonts cover little beyond basic Latin letters, so
network names with accents or emoji do not display properly.
