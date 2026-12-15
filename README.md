# Threader

Combine recent screenshots into one vertical image on Linux, macOS or Windows. Select screenshots in reading order, then copy the result or save a PNG in the Threads folder under Pictures.

The gallery shows the ten most recently modified PNG, JPEG or WebP files. On Linux it watches Screenshots under your XDG Pictures directory. On Windows it uses the system Screenshots folder. On macOS it reads the screenshot save location and defaults to the Desktop. Set `THREADER_SCREENSHOTS` to an absolute folder path before launch to override discovery on any platform.

Hold the right mouse button on a thumbnail to inspect it. Click a selection again to remove it. Use Reverse if you selected the newest first.

On Omarchy, the editor follows live theme changes. Other desktops use the original light palette. The theme does not change the exported image.

The sidebar estimates line counts from horizontal bands of contrasting pixels. Where that fails, it shows the screenshot height. Drag a card or its dotted handle to reorder captures. Nearby cards slide aside as you move. Hold near the top or bottom to scroll. Press Escape to cancel, or select a card and use the arrows. The zoom controls only affect the preview.

Merge overlaps checks the bottom of each screenshot against the top of the next. It removes a matching run of pixel rows when enough detail matches and some new content remains. Turn it off to preserve repeated lines. Different scales, fonts or compression can prevent a match.

Auto crop samples the edges of each screenshot and trims blank space around visible content. It runs locally without OCR or a model. Screenshots with varied edges keep their full frame. Turn off Auto crop to keep all original borders.

Threader left-aligns the results at their original scale, pads them to the widest block and leaves 20 px around the content inside each card. Saved PNGs and clipboard images have rounded cards with soft shadows on a light blue canvas. The 32 px outer margin matches the gaps between cards, each crossed by a centered vertical connector. The most common background fills each card. Auto crop harmonizes similar background colors and preserves contrasting ones for readability.

The input total and output canvas each have a 100 megapixel limit. Export uses 8-bit RGBA. Files stay local. The selection lasts until you close the window.

On macOS, use Command in place of Ctrl.

| Key | Action |
| --- | --- |
| 1 through 9, then 0 | Toggle a screenshot, newest first |
| Ctrl+C or Space | Copy the image |
| Ctrl+S | Save a PNG |
| Ctrl+Z / Ctrl+Shift+Z | Undo / redo |
| Ctrl++ / Ctrl+- | Zoom in / out |
| Ctrl+0 | Fit the thread |
| F5 | Refresh the gallery |
| ? | Show shortcuts |
| Q | Quit |

## Download a build

Download the package for your system from [GitHub Releases](https://github.com/adambuchweitz-org/threader/releases/latest).

- On Arch Linux x86-64, run `sudo pacman -U ./Threader-arch-x86_64.pkg.tar.zst` from the download directory.
- On Ubuntu 24.04 x86-64, run `sudo apt install ./Threader-ubuntu-amd64.deb` from the download directory.
- On macOS, unzip the universal archive and move Threader.app to Applications. The bundle includes Apple Silicon and Intel code.
- On Windows x64, extract the entire Windows zip and launch threader.exe alongside its DLLs and folders.

These builds have no publisher certificate or Apple notarization. The OS may warn or block launch. Untagged development builds are also available as artifacts on [Desktop workflow runs](https://github.com/adambuchweitz-org/threader/actions/workflows/desktop.yml) (extract the outer GitHub artifact archive first). Pushing a version tag such as `v0.1.0` publishes all four packages to GitHub Releases after every job passes.

## Build from source

Use CMake 3.21 or later, a C++17 compiler and Qt 6 with Base, Declarative, Quick Controls, SVG and image format plugins. Install the Qt platform plugin for your desktop. Run these commands from a shell with Qt on PATH and its prefix in CMAKE_PREFIX_PATH.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix stage
```

For a Mac bundle run `macdeployqt stage/Threader.app -qmldir=src -codesign=-`. On Windows use `windeployqt --release --qmldir src --no-compiler-runtime --no-opengl-sw --no-translations stage/threader.exe` from a Visual Studio developer shell. On Linux, `bin/test` builds and runs the tests. Install locally with `cmake --install build --prefix ~/.local` and ensure `~/.local/bin` is on the launcher's PATH.

## Qt and corresponding source

Threader uses Qt, copyright The Qt Company Ltd. and other contributors, under the GNU Lesser General Public License version 3 (LGPLv3). Threader links to Qt dynamically. The Linux packages use the system Qt libraries.

The Windows and macOS downloads include Qt 6.8.3. Download the corresponding source directly from Qt using these four archives.

- [Qt Base](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.tar.xz) includes Core, GUI, Network and the platform plugins.
- [Qt Declarative](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtdeclarative-everywhere-src-6.8.3.tar.xz) includes QML, Qt Quick and Quick Controls.
- [Qt SVG](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtsvg-everywhere-src-6.8.3.tar.xz) provides SVG support.
- [Qt Image Formats](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtimageformats-everywhere-src-6.8.3.tar.xz) includes the WebP and TIFF plugins.

You may modify Qt, replace it with a compatible build and reverse engineer Threader to debug those changes. On Windows, replace the matching DLLs and plugins alongside the executable. On macOS, replace the frameworks and plugins under `Threader.app/Contents` in a local copy and re-sign it with `codesign --force --deep --sign - Threader.app`. You can also rebuild Threader against your own Qt installation.

Each package includes `LGPL-3.0-only.txt`, `GPL-3.0-only.txt` and `Qt-third-party.txt` alongside this README in its license directory. The same files are available in the [source repository](https://github.com/adambuchweitz-org/threader/tree/main/licenses).

## Licensing

Threader uses the [MIT License](LICENSE), including starter code from David Heinemeier Hansson’s Omarchy app templates.

- Geist and Geist Mono by Vercel and basement.studio use the [SIL Open Font License 1.1](src/fonts/LICENSE.txt).
- Lucide icons use the [ISC license, with MIT terms for icons derived from Cole Bemis’s Feather project](src/icons/LICENSE).

The app includes these notices in `Licenses` beside the Windows executable, in `Threader.app/Contents/Resources/Licenses` on macOS, and under `share/doc/threader` on Linux.
