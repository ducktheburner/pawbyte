# Pawbyte for Windows — 0.3.0 preview

Native Win32 C++ port for Windows 10/11 (x64 target). No Qt, Electron,
Chromium, .NET application runtime, network access or administrator privileges are
required for the intended portable executable.

## Use
Extract the Windows binary release archive into a normal writable folder and
double-click Pawbyte.exe. The notification area (system tray) fox icon opens
the controls. Look in the hidden icons area if Windows hides the icon.
Right-click or click the tray icon; choose Quit Pawbyte to stop the program.
Middle-click the tray icon to toggle visibility.

| On a pet | Response |
|---|---|
| Left click | Pat, heart and small hop |
| Double click | Play, larger jump and star |
| Right click | Feed, snack reaction |
| Middle click | Sleep or wake |
| Hold left and drag | Reposition |

The tray menu also has interaction commands for all pets, three original
characters, 1–8 pets, 32/48/64/96 px, 3 speeds, 15/20/30 FPS, pause, hide,
respawn, fullscreen preference and optional launch at login.

The application saves preferences in %LOCALAPPDATA%\Pawbyte\settings.ini.
Autostart uses an optional per-user Run registry value and must be disabled before
moving or deleting the executable. To uninstall: disable Launch at login,
quit Pawbyte, and delete the executable. No installer or admin access required.

From PowerShell:
```powershell
.\Pawbyte.exe --settings
.\Pawbyte.exe --quit
```

## Implementation
- Small alpha-layered Win32 windows, not a fullscreen transparent overlay.
- GDI raster sprites using the original 16×16 pixel maps; no external graphics runtime.
- Shared native physics and interaction headers from the Linux engine.
- One animation timer, 20 FPS default, 15 FPS Eco. It stops when all pets
  are hidden, paused, or asleep on stable surfaces.
- WinEvent hooks for window geometry changes, debounced local enumeration;
  no window titles, images, process names or network data are collected.
- Visible, non-minimized, non-cloaked windows provide simplified ledges.
- Multi-monitor spawning on monitor work areas; fullscreen check on active
  window geometry, and optional launch at login.
- Windows per-monitor DPI-aware manifest and lightweight native tray menu.

## Build from source
On Windows, install Visual Studio 2022 Build Tools (Desktop development with C++),
Windows SDK and CMake. In a developer terminal:
```powershell
cmake -S windows -B build-windows -A x64
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
```
Executable: build-windows/Release/Pawbyte.exe.
The project uses the static MSVC C/C++ runtime; no separate VC redistributable
should be necessary for that build.

## GitHub Actions
The supplied workflow builds on Windows and publishes the portable executable
and ZIP as workflow artifacts. A successful workflow is needed before distributing
the binary. The workflow runs on changes to the Windows development branch or
by manual dispatch.

## Verification and limits
Standalone C++ physics, interaction, and pixel-art tests passed on Linux.
Full Windows compilation, live Windows UI/input, exact fullscreen detection,
DPI, CPU/RAM and actual .exe output are unverified in the creation environment;
no Windows compiler or Windows runner was available locally.
Window ledges are simplified rectangles rather than exact z-order occlusion.
Pets stay on their assigned monitor; vertical climbing and cross-monitor travel
are not implemented. Fullscreen detection uses focused window geometry and may
treat a borderless maximized window as fullscreen. This is an unsigned source
preview; do not bypass Windows security checks for an untrusted binary.
