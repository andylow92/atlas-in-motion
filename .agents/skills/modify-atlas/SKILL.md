---
name: modify-atlas
description: Customize the Atlas in Motion macOS screen saver's appearance, movement, globe, sky, performance or responsive layout. Render previews and test the edited native module.
---

# Modify Atlas in Motion

Work from the project root and edit the source. When a request is limited to one element, keep the others visually stable. For example, a new sky should preserve the globe’s geography, reflections, orbit and 16-second turn.

## Find the right controls

| Change | Entry point |
| --- | --- |
| Statue, face, skyline or columns | `head`, `sculpt` and `architecture` in `Source/Goldwork.h` |
| Globe materials, meridians, tilt or spin | `armillary` in `Source/Resources/Atlas.metal` |
| Cloud density, stars, gold finish or borders | `firmament`, `pinpoints`, `gild` and `frame` in the same shader |
| Moving lights, trails or circuit pulses | `lighting` in `Source/Lighting.h` |
| Camera drift, aspect ratio, clock periods or orbit | `layout` in `Source/Renderer.mm` and the shared `Source/Resources/ATFrame.h` |
| Retina sizing, host snapshots or frame rate | `Source/ScreenSaver.mm` |

The supplied geography map is enough for normal edits. The shader wraps the longitude seam. Keep frame time based on elapsed seconds so preview and Low Power Mode speeds agree. Use integer cycles for periodic terms on the 48-second movie timeline.

## Check the result

1. For a visual comparison, run `./build.sh preview` before editing and save the relevant output in a temporary directory. Repeat after editing. Compare the same time and display size on both versions.
2. Inspect `build/atlas.png`, `build/ultrawide.png` and `build/portrait.png`. Check the face and the gap under the globe, both hands, frame edges, and light alignment. For a motion change check moving output too.
3. Run `./build.sh`. The real view must paint on first draw, animate and resize. Resolve build or test failures before offering an install.
4. Share a preview and summarize the change. Use `./install.sh --built` only for a requested installation. To prepare a requested distribution, run `./build.sh package` and verify `(cd Downloads && shasum -a 256 -c SHA256SUMS)`. Keep publication separate.
