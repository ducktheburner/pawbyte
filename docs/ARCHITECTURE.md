# Architecture

Pawbyte uses three implementations with consistent character art, motion constants and interaction semantics: native Qt on Linux, GJS on GNOME, and Win32/GDI on Windows.

| Path | Purpose |
| --- | --- |
| `src/main.cpp` | Qt raster pet surfaces, interaction events, control menus, settings, session entry |
| `src/physics.hpp` | Shared native movement and ledge collision model |
| `src/interaction.hpp` | Native action and reaction state |
| `src/sprites.hpp` | Original hand-drawn character frames |
| `src/compositor.hpp` | Hyprland/Niri IPC snapshot parsers and debounced asynchronous feed |
| `kwin/` | KDE script sending local window rectangles over session D-Bus |
| `gnome/extension.js` | GNOME Shell actors, panel controls, input and geometry |
| `gnome/core.mjs` | JavaScript port of movement and interaction rules |
| `gnome/make-assets.py` | Build-time generator for PNG frames matching native sprite maps |
| `tests/` | Physics, interaction and mock/fixture adapter tests |
| `packaging/arch/` | Release package and writable-directory installer templates |
| `scripts/make-release.sh` | Generates the Arch release ZIP and checksums |
| [`windows/`](https://github.com/ducktheburner/pawbyte/tree/windows-dev/windows) (windows-dev branch) | Native alpha-layered Win32 pet windows, GDI sprites, notification area, WinEvent geometry and startup controls |
| [`.github/workflows/windows.yml`](https://github.com/ducktheburner/pawbyte/blob/windows-dev/.github/workflows/windows.yml) (windows-dev branch) | Windows x64 build, automated tests and portable artifact |

## Runtime data and boundaries

The KDE bridge publishes window rectangles and active fullscreen bounds to session D-Bus.
The Hyprland and Niri adapters use read-only compositor commands and events; they filter
inactive windows and use only the geometry fields they need. GNOME reads window frames
within Shell. No window titles, screenshots or application identities are saved to disk.
On Windows, WinEvent notifications trigger debounced local window-rectangle enumeration. Preferences are saved under `%LOCALAPPDATA%\Pawbyte`; optional startup is a per-user Run registry value. No window titles, screenshots or app identities are persisted. Only pet preferences and the optional startup entry persist.

## Performance

Native Qt/Win32 surfaces and GNOME actors are sized to the pets, not the entire screen.
Ledge and sprite caches avoid rebuilding geometry and artwork each animation frame.
A shared timer runs the simulation only while needed. The native compositor feeds can
still perform recovery snapshots even when all pets sleep; measured CPU and RAM figures
are outstanding.

## Current limitations

Niri's stable IPC may omit tiled-window positions. Its adapter skips unknown geometry
rather than inferring locations. Simplified collision platforms do not model occlusion
or vertical wall climbing. Pets spawn on different monitors but do not roam between them.
Live Linux compositor and Windows desktop behavior are not yet verified; Linux Qt CI reported a failure. The Windows x64 build and automated tests passed.
