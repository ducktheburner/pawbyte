# Contributing to Pawbyte

Thanks for contributing! Pawbyte is a small, native desktop project; changes should keep resource usage and compositor isolation in mind.

1. Fork the repository and create a feature or fix branch.
2. Build on a supported Linux session using the instructions in README.md.
3. Keep KDE, Hyprland and Niri behavior in the C++ native engine and GNOME behavior in the Shell adapter consistent where possible.
4. Run all CTest and JavaScript tests. Add a regression test for logic changes.
5. Include actual compositor version and whether Wayland or X11 was tested in your pull request.
6. Keep changes focused, avoid adding browser engines or unnecessary dependencies, and do not include private tokens, personal paths, or copyrighted assets you cannot license.

Please submit original artwork only, under the project's MIT license. Use pixel-art frames that match the existing visual style and test multiple scales. For performance claims, include measured CPU/RAM, pet count, FPS, compositor version, and methodology rather than estimates.

If a live test cannot be run, explicitly say so. The project is an early preview; compatibility reports are particularly useful.
