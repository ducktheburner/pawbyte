# Pawbyte 0.3.0 — multi-desktop preview

An Arch source package for four Linux desktop environments, plus a portable Windows x64 build on the `windows-dev` branch.
Pawbyte keeps the 0.2.0 interactions, controls, physics, original assets and lightweight design.
The native C++ Qt engine serves KDE, Hyprland and Niri. GNOME has a native Shell
extension with the same physics constants and interaction behavior ported to JavaScript;
no separate Qt process runs in GNOME.

## Windows 10/11 (x64): installation / upgrade

See the [Windows guide](WINDOWS.md). Download `Pawbyte-Windows-x64-0.3.0.zip` from the [release](https://github.com/ducktheburner/pawbyte/releases/tag/v0.3.0) if attached, or get the artifact from the [successful Windows build](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167). Quit an older instance, extract the ZIP, and double-click `Pawbyte.exe`. No administrator permissions or separate Qt runtime are required.

The native notification area menu offers all v0.2.0 pet interactions, count, sizes, speed, FPS, pause/hide, respawn, fullscreen preference and optional per-user login startup.

## Arch Linux: installation / upgrade
Quit any running older Pawbyte instance. Extract the ZIP, open a terminal inside
the extracted folder and run:
```sh
bash install.sh
```
The installer builds in a fresh writable user-owned cache directory and never
requires changing permissions of the downloaded folder. It installs the
pacman-managed package. Do not run the installer with sudo.
If missing, install the usual Arch build tools: `sudo pacman -S --needed base-devel`.

Then run `pawbyte` or use the app launcher.

### KDE Plasma 6 (Wayland or X11)
Open System Settings > KWin Scripts, enable Pawbyte Window Bridge (disable/re-enable
after upgrading), then switch focus to another window. Tray menu controls the pets.
### Hyprland (Wayland)
Run `pawbyte`. Read-only Hyprland IPC discovers active workspaces, window ledges
and fullscreen geometry. No custom compositor config required. If Waybar or another
status notifier tray is absent, Pawbyte opens its native controls window automatically.
### Niri (Wayland)
Run `pawbyte`. Uses Niri's read-only IPC and layer-shell. Pets can land on windows
whose viewport geometry is exposed, such as floating windows. Stable Niri IPC
may omit a tiled window's viewport position: Pawbyte skips unknown geometry and
falls to the screen floor instead of inventing positions. Top layer-shell surfaces
are visually covered by focused fullscreen windows; exact fullscreen simulation
suspension depends on exposed fullscreen data. Choosing not to hide uses the
overlay layer. Fractional scaling and viewport offsets need session testing.
### GNOME (Shell 46–51 targeted)
After the first package install (or update), log out and log back in so Shell
discovers/reloads the installed extension. Run `pawbyte` to enable it, or enable
**Pawbyte** in the Extensions app. Controls are in the GNOME top panel.
The extension is independent of the native Qt app and restores settings using GSettings.
GNOME extension enablement persists across logins; the "Show pets at login" toggle
chooses whether pets begin visible. To fully stop Pawbyte, choose Quit or disable
the extension. GNOME overview and lock screen hide all pet actors.

## Interaction controls (Linux and Windows)
- Left click: pat, heart and small hop.
- Double click: play, bigger jump and star.
- Right click: feed a treat; brief stationary snack reaction.
- Middle click: nap/wake; sleeping pixel Z.
- Hold left and drag: move pets.
- Interact with pets menu: Pat all, Feed all, Play with all, Nap time, Wake all.
- Three original characters (Ember fox, Moss frog, Cloud cat), mixed mode.
- 1–8 pets, 32/48/64/96 px, slow/normal/fast speed, 15/20/30 FPS.
- Pause, hide, respawn, fullscreen preference, login preference, quit.
- Multiple monitors distribute pets across outputs (no cross-monitor roaming yet).

On KDE/Hyprland/Niri, run `pawbyte --settings` to reopen the controls window
even without a tray; `pawbyte --quit` stops the native instance.
The native login toggle writes a per-user XDG autostart entry. For Hyprland/Niri
sessions that do not process XDG autostart, add the command yourself if desired:
Hyprland config: `exec-once = pawbyte`; Niri config: `spawn-at-startup "pawbyte"`.
No compositor configuration files are modified automatically.

## Lightweight implementation
C++/Qt raster windows or tiny GNOME Shell actors; no Electron, browser engine,
or Python runtime. Default 20 FPS, Eco 15 FPS. Pre-scaled sprites, cached
window geometry, redraw only on visual changes, one shared simulation timer that
stops when hidden, paused or sleeping on stable surfaces. GNOME uses native
window signals; Hyprland/Niri listen to IPC events and use debounced asynchronous
read-only snapshots plus a three-second recovery refresh. No compositor queries
occur inside the animation loop. Small window-sized input surfaces rather than
a fullscreen overlay. No accounts, telemetry, network calls or ads.
KWin sends local geometry only. Native IPC reads local compositor responses
in memory, uses geometry/workspace fields, and does not persist titles or identifiers.

## Remove on Windows

Disable **Launch at login**, quit Pawbyte, and delete the extracted folder.
Optional: delete only `%LOCALAPPDATA%\Pawbyte\settings.ini`.

## Remove on Arch Linux
Quit Pawbyte and disable its KWin bridge or GNOME extension, as appropriate.
```sh
sudo pacman -R pawbyte
```
Optional: remove only Pawbyte settings ~/.config/Pawbyte/Pawbyte.conf and
~/.config/autostart/pawbyte.desktop. Remove a manually added compositor startup line
if you created one. GNOME settings can be reset with
`dconf reset -f /org/gnome/shell/extensions/pawbyte/`.

## Verification and limitations
- Standalone native physics and interaction tests: passed.
- Mocked KWin bridge test: passed.
- GNOME JavaScript physics/interaction tests, syntax, schema, and all generated
  original PNG assets: checked.
- Installer permissions tested with a mock makepkg in a read-only source folder.
- Qt-dependent compositor parser fixtures are included for CTest during local
  installation; not run in our creation environment (no Qt headers or CMake).
- Arch native Qt CI reported a build failure; real GNOME Shell extension loading and live KDE, Hyprland and Niri sessions remain unverified. GNOME version targets are not a verified compatibility certification.
- Windows x64 GitHub Actions build and automated tests passed; actual Windows desktop compatibility and CPU/RAM consumption are not measured.
- Window tops are simplified platforms, not full occlusion geometry; vertical
  climbing and cross-monitor travel are not implemented. Niri tiled geometry
  remains limited by its IPC.

## Build tests
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
node tests/bridge_test.js
node tests/gnome_core_test.mjs
```
