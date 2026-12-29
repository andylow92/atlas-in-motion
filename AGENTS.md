# Working on Atlas in Motion

This is a native macOS ScreenSaverView written in Objective-C++ and Metal. The editable source lives in `Source/`. The project builds offline. The movie export is optional.

## Choose a workflow

- For installation, updates, removal or a blank preview, use [install-atlas](.agents/skills/install-atlas/SKILL.md).
- For changes to the scene, motion or layout, use [modify-atlas](.agents/skills/modify-atlas/SKILL.md).
- Work from the repository root. Keep generated output in `build/`. Run `./build.sh package` only when updating the distributable ZIP. A local edit or build does not request installation or publication.

## Keep these behaviors intact

- `Source/ScreenSaver.mm` composites the Metal buffer inside AppKit’s `drawRect:`. macOS can request a still before it starts animation or attach a preview with zero bounds. An independent Metal subview previously produced black snapshots.
- `Source/Renderer.mm` computes layout in pixels. Match the actual backing size when the window changes displays. Reflow the wings around the central figure and keep the globe circular.
- The globe, hands, architecture and highlights share design coordinates. Update corresponding light paths in `Source/Lighting.h` when moving architecture in `Source/Goldwork.h`.
- The saver animates continuously with independent clocks. The optional movie uses a 48-second repeating timeline. Keep looped motion continuous across the last frame.

## Verification

Run `./build.sh` on a Mac with Metal and a logged-in desktop. It builds both CPU architectures and checks live AppKit pixels, including after several resizes. For visual edits, inspect the three images from `./build.sh preview`. For installer edits, also run `scripts/test-install.sh`, which uses a temporary home. If a Mac is unavailable, state which checks remain.

Keep user-specific paths, certificates, signing credentials and full-size movies out of Git. The prebuilt ZIP and its checksum belong together in `Downloads/`.
