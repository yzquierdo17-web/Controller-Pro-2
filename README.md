# Controller Pro

A controller tool for Windows, in the spirit of DS4Windows and Steam Input: it reads your
physical pad, processes it, and presents it to games as a virtual Xbox 360 controller.

- **DualSense / DualSense Edge over HID** (USB or Bluetooth): gyro, touchpad, mute button,
  lightbar, rumble and adaptive-trigger resistance
- **Any other SDL-supported pad** (Xbox, Switch Pro, 8BitDo, GameSir, ...), with gyro where the pad has one
- **Virtual Xbox 360 output** through ViGEmBus, with game rumble passed back to your controller
- **Stick processing**: per-stick radial deadzones, response curve, anti-deadzone, optional smoothing
- **Gyro aiming** mapped onto the right stick, always or only while L2 is held
- **3-second calibration** (F6): stick center offsets, suggested deadzones, gyro bias
- **Per-game profiles** that switch automatically with the foreground game
- **Lua remapping** with hot reload
- **Overlay** with live sliders and input/output traces

## Requirements

1. [ViGEmBus driver](https://github.com/nefarius/ViGEmBus/releases) (reboot after installing)
2. Recommended: [HidHide](https://github.com/nefarius/HidHide/releases). Without it, games see
   both your real controller and the virtual one, which can mean double inputs. Hide the
   physical pad and allow `ControllerPro.exe` in HidHide's application list.
3. Turn off Steam Input for the game (or Steam's PlayStation/Xbox configuration support), or
   Steam will remap the virtual pad again on top of this.

## Build

Needs Visual Studio 2022 (C++ workload), CMake 3.25+, Ninja and vcpkg with `VCPKG_ROOT` set.
From a *x64 Native Tools Command Prompt*:

    cmake --preset windows-x64
    cmake --build --preset windows-x64-release
    ctest --preset windows-x64-tests

## Run

From the repo root:

    .\build\ControllerPro.exe

It uses `config/default.ini`, `profiles/` and `scripts/main.lua` from the current folder (or
from next to the exe if there's no `config` folder here, which is how the release zip works).

## Hotkeys

| Key | Action |
| --- | --- |
| Insert | Engine on/off (off = plain passthrough, lightbar turns dim white) |
| F2 | Reload Lua script |
| F3 | Reload config and profiles |
| F4 | Show/hide overlay |
| F5 | Toggle overlay click-through |
| F6 | Calibrate (put the controller down, hands off, 3 s; lightbar turns orange) |
| F7 | Save current settings to the active profile, or `default.ini` |
| F8 | Revert to saved settings |

The overlay sits on top of borderless/windowed games. It can't draw over exclusive fullscreen.

## Gyro

Enable it in the overlay under *Gyro aiming*. If turning the controller moves the camera the
wrong way, tick *Invert X* / *Invert Y*. Run calibration (F6) with the controller on a table
first so it doesn't drift.

## Tests

The engine (deadzones, curves, gyro mapping, calibration, config, Lua, DualSense report
parsing) is portable and its tests run on any OS; only the app itself is Windows-only.
