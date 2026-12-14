# Threader

Combine recent screenshots into one vertical image on Linux. Open Threader from the app launcher. Select screenshots in reading order, then copy the result or save a PNG in `~/Pictures/Threads`.

The gallery watches the Screenshots folder inside your XDG Pictures directory and shows the ten most recently modified PNG, JPEG or WebP files. Hold the right mouse button on a thumbnail to inspect it. Click a selection again to remove it. Use Reverse if you selected the newest first.

The sidebar estimates line counts from horizontal bands of contrasting pixels. Where that fails, it shows the screenshot height. Drag the dotted handles to reorder captures or select one and use the arrows. The zoom controls only affect the preview.

Merge overlaps checks the bottom of each screenshot against the top of the next. It removes a matching run of pixel rows when enough detail matches and some new content remains. Turn it off to preserve repeated lines. Different scales, fonts or compression can prevent a match.

Auto crop samples the edges of each screenshot and trims blank space around visible content. It runs locally without OCR or a model. Screenshots with varied edges keep their full frame. Turn off Auto crop to keep all original borders.

Threader left-aligns the results at their original scale, pads them to the widest block and adds a 20 px outer margin. A short vertical line connects each pair across a 20 px gap. The most common background fills the canvas. Auto crop harmonizes similar background colors and preserves contrasting ones for readability.

The input total and output canvas each have a 100 megapixel limit. Export uses 8-bit RGBA. Files stay local. The selection lasts until you close the window.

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

## Build and install

Use a C++17 compiler, CMake, Qt 6 Base, Declarative, SVG and Wayland. Run the following from the repository.

```sh
bin/test
cmake --install build --prefix ~/.local
```

Make sure `~/.local/bin` is on the launcher's PATH.
