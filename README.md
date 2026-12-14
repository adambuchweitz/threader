# Threader

Combine recent screenshots into one vertical image on Linux. Open Threader from the app launcher. Select screenshots in reading order, then copy the result or save a PNG in `~/Pictures/Threads`.

The gallery watches the Screenshots folder inside your XDG Pictures directory and shows the ten most recently modified PNG, JPEG or WebP files. Hold the right mouse button on a thumbnail to inspect it. Click a selection again to remove it. Use Reverse if you selected the newest first.

Threader centers each image at its original pixel dimensions. Extra space is transparent. Export uses 8-bit RGBA and caps the canvas at 100 megapixels. Files stay local. The selection lasts until you close the window.

| Key | Action |
| --- | --- |
| 1 through 9, then 0 | Toggle a screenshot, newest first |
| Ctrl+C or Space | Copy the image |
| Ctrl+S | Save a PNG |
| Ctrl+Z / Ctrl+Shift+Z | Undo / redo |
| F5 | Refresh the gallery |
| ? | Show shortcuts |
| Q | Quit |

## Build and install

Use a C++17 compiler, CMake, Qt 6 Base, Declarative, SVG and Wayland. Run the following from the repository.

```sh
bin/test
cmake --install build --prefix ~/.local
```

Make sure `~/.local/bin` is on the launcher's PATH.
