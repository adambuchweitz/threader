# Threader

Combine recent screenshots into one vertical image on Linux. Open Threader from the app launcher. Select screenshots in reading order, then copy the result or save a PNG in `~/Pictures/Threads`.

The gallery watches the Screenshots folder inside your XDG Pictures directory and shows the ten most recently modified PNG, JPEG or WebP files. Hold the right mouse button on a thumbnail to inspect it. Click a selection again to remove it. Use Reverse if you selected the newest first.

The sidebar estimates line counts from horizontal bands of contrasting pixels. Where that fails, it shows the screenshot height. Drag a card or its dotted handle to reorder captures. Nearby cards slide aside as you move. Hold near the top or bottom to scroll. Press Escape to cancel, or select a card and use the arrows. The zoom controls only affect the preview.

Merge overlaps checks the bottom of each screenshot against the top of the next. It removes a matching run of pixel rows when enough detail matches and some new content remains. Turn it off to preserve repeated lines. Different scales, fonts or compression can prevent a match.

Auto crop samples the edges of each screenshot and trims blank space around visible content. It runs locally without OCR or a model. Screenshots with varied edges keep their full frame. Turn off Auto crop to keep all original borders.

Threader left-aligns the results at their original scale, pads them to the widest block and leaves 20 px around the content inside each card. Saved PNGs and clipboard images have rounded cards with soft shadows on a light blue canvas. The 32 px outer margin matches the gaps between cards, each crossed by a centered vertical connector. The most common background fills each card. Auto crop harmonizes similar background colors and preserves contrasting ones for readability.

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
