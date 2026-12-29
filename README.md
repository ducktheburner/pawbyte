<div align="center">

<img src="pawbyte.svg" width="104" alt="Pawbyte logo">

# Pawbyte

**Tiny paws. Big desktop energy.**

Lightweight, interactive pixel-art desktop pets for **KDE Plasma · GNOME · Hyprland · Niri · Windows 10/11 (x64)**.

[![Version](https://img.shields.io/badge/version-0.3.0-blue)](CHANGELOG.md)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-1793d1)](docs/INSTALL.md)

<img src="gnome/assets/0-0-0-96.png" width="80" alt="Ember fox">
<img src="gnome/assets/1-0-0-96.png" width="80" alt="Moss frog">
<img src="gnome/assets/2-0-0-96.png" width="80" alt="Cloud cat">

[Installation](#installation) · [Controls](#pet-interactions) · [Desktop support](#desktop-support) · [Build from source](#build-from-source)

</div>

> **Preview release:** v0.3.0 is an early cross-platform preview. The Windows x64 GitHub Actions build and automated tests have passed ([build #52594432167](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167)). Linux standalone logic tests pass, but Arch native Qt workflow has reported a build failure. No full live compositor or Windows desktop compatibility certification yet. Please report regressions.

## Features

- Three original pixel-art pets: Ember fox, Moss frog and Cloud cat.
- Gravity, walking, idle animations, random jumps and window-top landing where geometry is available.
- Pat, feed, play, nap and wake your pets; drag them around your desktop.
- Choose up to eight pets, four sizes, three speeds and 15/20/30 FPS.
- Pause, hide, respawn, distraction-free fullscreen preference and startup controls.
- A native system tray menu, standalone controls on trayless desktops, or GNOME top-panel menu.
- Multi-monitor spawning and saved preferences.
- No Electron, Chromium, ads, accounts, telemetry or internet access at runtime.

## Installation

### Windows 10 / 11 (64-bit)

1. Open [Releases](https://github.com/ducktheburner/pawbyte/releases/tag/v0.3.0) and download `Pawbyte-Windows-x64-0.3.0.zip` under Assets. If it has not yet been attached to the release, the successful [Windows CI run](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167) provides the `pawbyte-windows-x64` artifact (GitHub sign-in may be required).
2. Extract the portable ZIP into a folder you own.
3. Double-click `Pawbyte.exe`. Open its fox icon in the Windows notification area to control the pets.

No setup wizard, administrator privileges, separate Qt installation, or Electron runtime is required. The executable is unsigned; verify its provenance and checksum before running. The Windows source is maintained on the [windows-dev branch](https://github.com/ducktheburner/pawbyte/tree/windows-dev).

[Detailed Windows guide](docs/WINDOWS.md).

### Arch Linux

1. Download the Arch ZIP from the repository's [Releases](../../releases) page.
2. Extract it, open a terminal in the extracted folder and run:

```bash
bash install.sh
```

If the base development tools are not already installed:

```bash
sudo pacman -S --needed base-devel
```

The installer builds a normal pacman-managed package in a fresh writable user-owned cache directory. It works even if the extracted release folder is read-only; do not run the installer with sudo.

Launch Pawbyte:

```bash
pawbyte
```

On native desktops, open controls or quit with:

```bash
pawbyte --settings
pawbyte --quit
```

Read the [detailed installation guide](docs/INSTALL.md) for GNOME's first-launch steps, KDE's optional bridge, autostart and compositor-specific notes.

## Desktop support

| Desktop | Backend | Window interactions | Status |
| --- | --- | --- | --- |
| KDE Plasma 6 | C++/Qt + LayerShellQt; X11 fallback | KWin geometry bridge | Preview, not live-tested |
| GNOME Shell 46–51 | Native GJS Shell extension | Mutter window geometry | Preview, versions not certified |
| Hyprland | C++/Qt + layer-shell | Read-only Hyprland IPC | Preview, not live-tested |
| Niri | C++/Qt + layer-shell | Read-only Niri IPC, geometry permitting | Preview, not live-tested |
| Windows 10/11 x64 | Native C++/Win32 + GDI | Visible window rectangles and WinEvent notifications | CI build/tests passed; live desktop testing pending |

On KDE, enable **Pawbyte Window Bridge** in System Settings → KWin Scripts for window-aware movement. On GNOME, log out and back in once after installing or upgrading, then run `pawbyte` or enable the Pawbyte extension. Hyprland and Niri need no additional compositor configuration for normal launch.

**Niri limitation:** The stable IPC may omit tiled-window viewport positions. Pawbyte skips unknown positions instead of guessing, so pet interactions work independently of window ledges and fullscreen simulation suspension may be limited. Focused fullscreen windows normally cover top-layer surfaces.

## Pet interactions

| Action | Response |
| --- | --- |
| Left-click | Pat the pet; heart and small hop |
| Double left-click | Play; bigger jump and star |
| Right-click | Feed a treat; snack reaction |
| Middle-click | Toggle sleep or wake |
| Hold left-click and drag | Reposition the pet |

The **Interact with pets** menu also supports Pat all, Feed all, Play with all, Nap time, and Wake all. There are no hunger penalties, required upkeep or notifications demanding attention.

## Designed to be lightweight

Pawbyte uses tiny native Qt raster windows on KDE, Hyprland and Niri, small Shell actors on GNOME, and native alpha-layered Win32 windows on Windows. It does not run a full-screen transparent webview.

- C++17 and Qt 6 for the Linux native desktops; GJS inside GNOME Shell; C++17 and Win32/GDI on Windows.
- One shared simulation timer, default 20 FPS; optional 15 FPS Eco mode.
- Cached pixel sprites and window ledges, redraws only when required.
- Simulation halts when pets are hidden, paused, or all sleeping on stable surfaces.
- Debounced, local compositor event handling; no IPC queries inside the frame loop.
- No network access and no background browser process.

Actual RAM and CPU figures have not yet been measured on the supported desktop sessions.

## Build from source

On Arch:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-wayland layer-shell-qt
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Other Linux distributions may provide the necessary Qt 6 and LayerShellQt development packages under different names; their packaging is not supported yet.

Run the native binary from the build directory for KDE/Hyprland/Niri (requires an actual supported session):

```bash
./build/pawbyte --settings
```

The GNOME extension is installed by the Arch package. See [architecture](docs/ARCHITECTURE.md) for the source layout.

### Build Windows from source

Check out the [windows-dev branch](https://github.com/ducktheburner/pawbyte/tree/windows-dev), which contains the native Win32 project. Install Visual Studio C++ Build Tools, Windows SDK and CMake, then open a developer terminal:

```powershell
cmake -S windows -B build-windows -A x64
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
```

The output is `build-windows/Release/Pawbyte.exe`. GitHub Actions also generates a portable Windows ZIP and SHA-256 checksum from this branch. No Linux build files are required for the Windows target.

### Tests without a desktop session

```bash
g++ -std=c++17 tests/physics_test.cpp -o /tmp/pawbyte-physics && /tmp/pawbyte-physics
g++ -std=c++17 tests/interaction_test.cpp -o /tmp/pawbyte-interaction && /tmp/pawbyte-interaction
node tests/bridge_test.js
node tests/gnome_core_test.mjs
```

Qt-dependent parser tests are included in CTest. The Arch CI workflow has run but reported a build failure; the Windows x64 build and automated tests completed successfully.

### Create an Arch release ZIP

```bash
bash scripts/make-release.sh
```

The ZIP and SHA-256 checksum are written to `dist/`. The release is a source installer, not a prebuilt binary.

## Uninstall

### Windows

Disable **Launch at login** in the notification area menu, quit Pawbyte, then delete its extracted folder. Optionally remove only its settings file at `%LOCALAPPDATA%\Pawbyte\settings.ini`.

### Arch Linux

Quit Pawbyte and disable the KWin bridge or GNOME extension if enabled.

```bash
sudo pacman -R pawbyte
```

Remove optional Pawbyte-only settings or startup entries as described in [docs/INSTALL.md](docs/INSTALL.md).

## Contributing

Bug reports, compatibility testing, original pixel characters and improvements are welcome. Please include the platform and version, compositor/session type on Linux, and actual error logs. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Pawbyte's source code and included original pixel art are available under the [MIT License](LICENSE). Qt, KDE, GNOME, compositor components and Microsoft Windows are independent projects/products with their own licenses. Pawbyte is not affiliated with those projects.
