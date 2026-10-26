# Halloween house: ESP32 lighting

[Español](README.md) · **English**

PlatformIO firmware for a classic ESP32 WROOM-32. Two independent data outputs control five PL9823 props and a 26-LED WS2812 strip. A local web page provides large illustrated play buttons and a separate settings page.

## Model photos

![Full view of the illuminated Halloween house](casa-halloween-vista-general.jpeg)

![Close-up of the illuminated cauldron, lanterns and pumpkin](casa-halloween-detalle.jpeg)

## Build and upload

1. Open this folder in VS Code with the PlatformIO IDE extension.
2. Select **esp32dev_en** in PlatformIO for the English interface, then run **Upload**. The default **esp32dev** environment uses Spanish. No filesystem upload is needed.
3. Connect your phone to **Casa-Halloween**, password **calabaza123**. Stay connected even if your phone says the network has no Internet.
4. Open **http://192.168.4.1** to play, or **http://192.168.4.1/setup** for settings.

From the PlatformIO terminal:

```sh
pio run -e esp32dev_en -t upload
```

If automatic port detection fails, append `--upload-port COM8`, replacing COM8 with your board's current port. Switching languages requires uploading the other firmware environment. Both versions use the same saved lighting settings and wiring.

## Wiring

LED positions below start at 1.

| Output | Data pin | LED order |
| --- | --- | --- |
| PL9823 | GPIO23 | Potion → fire → lantern 1 → lantern 2 → pumpkin |
| WS2812 | GPIO19 | Lower floor (1–13) → upper floor (14–26) |

Connect each output through a 330-ohm series resistor to the first LED's DIN. Connect DOUT to the next LED's DIN, following the strip arrows. The two outputs are independent; do not connect the WS2812 strip after the PL9823 chain. PL positions 6–10 remain off.

Power the LEDs from a regulated **5 V** supply. Join supply ground, all LED grounds and ESP32 ground. Power the ESP32 by USB; do not connect the external positive supply to USB or 3V3. Place a 100 nF capacitor across each PL9823's supply pins. Direct 3.3 V data was tested on this model; use a 74AHCT125 powered at 5 V if level conversion is needed.

The lower floor is the first strip segment. The English interface uses “lower floor” and “upper floor” to avoid regional differences in floor numbering.

## Play page

- **Boo!**: starts dark, wakes the pumpkin, fades lantern 1 and then lantern 2 on, lights the house, then runs the window program selected in settings. Potion and fire remain off during this story.
- **Potion**: wakes the fire and potion, followed by the pumpkin, lanterns and house; then starts the selected window program.
- **Party**: gently brings on the props and house, then starts the selected window program.
- **Bedtime**: fades the currently enabled lights out over four seconds.
- **My turn to play**: seven buttons immediately toggle potion, fire, both lanterns, pumpkin, downstairs and upstairs. A manual tap interrupts the story. Floors use steady light; props retain their configured effects.
- **All lights off**: switches everything off immediately.

Play controls do not overwrite saved settings. Restarting restores the last saved setup.

## Settings

Each PL prop has its own switch, base colour, brightness and effect: steady light, candle, fire, breathing potion or gentle pulse. Defaults are green potion, orange fire, warm candle lanterns and a blue pumpkin.

Each floor has a switch, LED count and colour. Turning a floor off preserves its physical space in the strip. The total limit is 300 WS2812 LEDs; actual usable brightness and length depend on the power supply and wiring.

The ten house programs are steady floors, sequential windows, alternating floors, bottom to top, top to bottom, up and down, random windows, simultaneous groups, groups alternating between floors, and floor halves. Step time is adjustable from 150 to 5000 ms. Optional colour cycling alternates the two selected floor colours.

Fixed window groups:

| Floor | Groups |
| --- | --- |
| Lower | 1–3 · 4–6 · 9–11 · 12–13 |
| Upper | 14 · 16–17 · 19–20 · 21–22 |

Window programs leave LEDs 7, 8, 15, 18 and 23–26 off. Whole-floor programs use all LEDs. Floor halves run **1–7 → 8–13 → 14–20 → 21–26**, with only one half lit at a time.

**Preview settings** applies the form and stops any story without saving to permanent memory. **Apply and save** also saves for the next startup. **Restore default scene** replaces the form with the proposed scene and applies it; save separately to keep it after restarting. **Turn everything off now** discards unapplied form changes and switches off the scene.

## Local preview and checks

The preview simulates the ESP32; it does not control physical LEDs. In PowerShell:

```powershell
$env:UI_LANGUAGE = 'en'
node scripts/preview.mjs
```

Open **http://127.0.0.1:8765**. Omit the environment variable, or set it to `es`, for Spanish.

```powershell
node scripts/test-home.mjs
node scripts/test-ui.mjs
$env:UI_LANGUAGE = 'en'
node scripts/test-home.mjs
node scripts/test-ui.mjs
```

The `prueba_pl` environment is a standalone single-LED diagnostic on GPIO23. It cycles red, green, blue and off every two seconds, without Wi-Fi or changes to saved settings. Upload `esp32dev` or `esp32dev_en` afterwards to restore the house.

## Source files

- `src/main.cpp`: web server, validation and persistence.
- `src/lighting.h`: configuration, LED layout and lighting effects.
- `src/playback.h`: non-blocking stories and live controls.
- `src/language.h`: firmware language selection.
- `src/home_ui.h`, `src/web_ui.h`: Spanish play and setup pages.
- `src/home_ui_en.h`, `src/web_ui_en.h`: English play and setup pages.
- `scripts/preview.mjs`: local simulated web server.
- `scripts/test-home.mjs`, `scripts/test-ui.mjs`: interface behaviour checks.
