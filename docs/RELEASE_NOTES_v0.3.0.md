# Pawbyte v0.3.0 — Multi-desktop preview

Pawbyte now targets KDE Plasma, GNOME, Hyprland and Niri through an Arch source package, and Windows 10/11 (x64) through a portable native Win32 build.

## Highlights

- Three original pixel-art desktop pets with pat, feed, play, nap, wake and drag interactions.
- GNOME Shell extension with a native top-panel menu.
- Hyprland and Niri Wayland adapters with local read-only IPC.
- Native settings window for desktops without a system tray.
- Preserved 15/20/30 FPS controls, sprite and geometry caching, and stopped simulation when idle, hidden or paused.
- The Arch installer uses a writable user-owned cache directory.
- Windows native notification area controls, all pet interactions, window-ledges, fullscreen preference and per-user launch at login.

## Install

### Windows 10/11 (64-bit)

Download `Pawbyte-Windows-x64-0.3.0.zip` under Assets, extract it, and run `Pawbyte.exe`. If the ZIP is not attached to this release, obtain the `pawbyte-windows-x64` artifact from the [successful Windows build](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167). No separate Qt installation or administrator privileges required. The portable executable is unsigned; verify the checksum and provenance.

### Arch Linux

Download and extract **Pawbyte-Arch-0.3.0.zip**, then run:

```bash
bash install.sh
pawbyte
```

On KDE, enable Pawbyte Window Bridge for window landing. On GNOME, log out and back in once after installing to discover the extension. See the README for the other desktops.

## Known issues / verification

This is a **cross-platform preview**, not a verified stable compatibility release. Linux is a source installer; Windows is a portable binary build.
Standalone physics and interaction tests, GNOME core/syntax/schema/asset checks, mocked
KWin bridge and mock installer checks passed during preparation. Full Qt compilation,
Qt-dependent parser tests, CPU/RAM measurements and live compositor checks remain pending. Arch CI has reported a build failure. The [Windows x64 build](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167) and automated tests completed successfully; live Windows testing remains pending.
Niri tiled-window ledges may be unavailable when geometry is not exposed.

## Assets

- `Pawbyte-Arch-0.3.0.zip` — Arch source installer.
- `Pawbyte-Arch-0.3.0.zip.sha256` — Arch ZIP integrity checksum.
- `Pawbyte-Windows-x64-0.3.0.zip` — portable Windows x64 executable archive (when attached).
- `Pawbyte-Windows-x64-0.3.0.zip.sha256` — Windows ZIP integrity checksum (when attached).
