# Rainbow Saber

A two-zone lighting controller and browser interface for a cosplay prop.

![Burgundy and black housing with a recessed cable channel](overview.jpg)

I wanted the two light zones to keep different colours and effects without making the operator switch between pages. The controller serves a single panel over local Wi-Fi. Each zone has its own palette, brightness and animation controls.

## Preview without hardware

Download the repository and open [Demo.html](Demo.html) locally in a browser. Try a colour, switch one zone to Pulse, then use Lights off. The preview uses simulated state and does not connect to a device.

## Code map

| File | Role |
| --- | --- |
| [RgbKatana.ino](RgbKatana.ino) | Arduino sketch entry point |
| [Panel.h](Panel.h) | Embedded English web interface |
| [Controller.h](Controller.h) | Light effects, controls and status reporting |
| [Config.h](Config.h) | Board definitions and limits |

## Development

The sketch targets the classic ESP32 with Arduino-ESP32 3.x and FastLED. Keep the four sketch files together in a folder named RgbKatana. Add a private Secrets.h beside Config.h containing a constexpr char array called PASSWORD with a unique 8–63 character ASCII passphrase. The build intentionally stops if the file is absent. Never commit Secrets.h.

## Scope

This is a software and housing prototype. The render shows a finish study. The web preview demonstrates interface behaviour only. The physical fit, battery readings and electrical design have not been validated. A software light control does not disconnect power.
