# Windows edition

Pawbyte's native Windows 10/11 x64 port is maintained on the [windows-dev branch](https://github.com/ducktheburner/pawbyte/tree/windows-dev).
The [Windows x64 GitHub Actions job](https://github.com/ducktheburner/pawbyte/actions/runs/52594432167) completed its build, automated tests and artifact upload successfully. Actual live Windows desktop testing remains pending.

## Download and run

1. Visit [the v0.3.0 release](https://github.com/ducktheburner/pawbyte/releases/tag/v0.3.0). Under Assets download `Pawbyte-Windows-x64-0.3.0.zip` and its SHA-256 checksum when attached.
2. If the Windows ZIP is not attached yet, visit the successful Actions run linked above and download the `pawbyte-windows-x64` artifact (GitHub sign-in may be required).
3. Verify the ZIP checksum. In PowerShell: `Get-FileHash .\Pawbyte-Windows-x64-0.3.0.zip -Algorithm SHA256` and compare it with the checksum file.
4. Extract the portable ZIP into a folder you own. Double-click `Pawbyte.exe`.
5. Look for the fox icon in the Windows notification area, including hidden icons.

No installer, administrator privileges, separate Qt installation, Electron, or additional VC runtime should be needed for the static MSVC build. This preview executable is unsigned; verify its provenance and follow Windows security guidance.

## Controls

| Mouse action | Reaction |
| --- | --- |
| Left-click | Pat and heart |
| Double-click | Play and star |
| Right-click | Feed |
| Middle-click | Sleep or wake |
| Hold left-click and drag | Move |

Click or right-click the fox tray icon to manage pets. Choose character, count, size, movement speed, 15/20/30 FPS, pause, hide, respawn, fullscreen preference, login startup or Quit. Middle-clicking the tray icon toggles visibility.

PowerShell commands from the executable folder:

```powershell
.\Pawbyte.exe --settings
.\Pawbyte.exe --quit
```

## Uninstall

Disable Launch at login before moving the executable, quit Pawbyte, and delete the extracted folder. Optional preferences: `%LOCALAPPDATA%\Pawbyte\settings.ini`. The startup toggle uses a per-user Run registry value.

## Build

Clone the same repository and switch to `windows-dev`. Install Visual Studio C++ Build Tools with the Windows SDK and CMake, then use:

```powershell
cmake -S windows -B build-windows -A x64
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
```

Output: `build-windows/Release/Pawbyte.exe`. The GitHub Actions workflow packages the portable executable and checksum.

## Known limits

Window ledges are simplified rectangles, pets remain on their assigned monitor, and fullscreen detection uses focused-window geometry. Windows live graphics/input, DPI behavior and measured CPU/RAM are unverified; report reproducible issues.
