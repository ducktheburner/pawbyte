# Changelog

All notable project changes are documented here.

## 0.3.0 — 2026-12-30

### Added
- Hyprland and Niri native Wayland integration using local, read-only IPC.
- Native GNOME Shell extension with original assets and matching pet interaction behavior.
- Standalone controls window for trayless desktops; `--settings` and `--quit` commands.
- A session-aware launcher, compositor parser fixtures and GNOME core tests.
- Windows 10/11 x64 native Win32 port on the `windows-dev` branch, with the same three pets, interactions, window-ledges, tray controls and login option.
- Portable Windows executable, ZIP and checksum built by Windows GitHub Actions; automated build/tests passed.

### Retained
- All v0.2.0 interactions, character choices, movement and performance controls.
- KDE KWin bridge and X11 fallback.
- User-owned cache directory installer and typed LayerShellQt anchor flags.

### Limitations
- Live Linux compositor and Windows desktop testing remain pending; Linux Qt CI reported a build failure. Windows native CI passed.
- Niri may omit tiled-window geometry; vertical climbing and cross-monitor movement are not implemented.

## 0.2.0 — 2026-12-30
- Pat, feed, play, nap, wake, drag and pixel reactions.
- Pre-cached sprites and window ledges, 20 FPS default, stop timer for sleeping pets.
- Fixed installer writable-directory failure and LayerShellQt anchor flag type.

## 0.1.0 — 2026-12-29
- Initial KDE source preview with three characters, basic physics, tray controls and optional KWin bridge.
