# Atlas in Motion

A native Mac screen saver in gold and midnight blue. Atlas holds a rotating globe above an Art Deco skyline. Stars drift behind him, and points of light travel around the orbit and through the city.

**[Download the Mac screen saver](Downloads/Atlas-in-Motion-macOS.zip)** · [Install](#install-on-a-mac) · [Customize with Codex](#customize-with-codex) · [4K still](docs/atlas-4k.webp)

[![Animated preview of Atlas holding a gold and blue globe above a glowing city](docs/atlas.webp)](docs/atlas-4k.webp)

The globe turns once every 16 seconds. Metal renders the scene live at your display’s pixel density. The architecture adapts to laptop, portrait and ultrawide screens. The saver works offline.

## Install on a Mac

Use a Metal-capable Mac running macOS 12 or later. The download contains an Apple silicon and Intel universal bundle. The prebuilt version needs no development tools.

1. Open [Atlas-in-Motion-macOS.zip](Downloads/Atlas-in-Motion-macOS.zip). If you downloaded the whole project, find this ZIP in **Downloads** inside the project folder.
2. Double-click **Atlas in Motion.saver** in the extracted folder and install for your account.
3. In **System Settings → Wallpaper → Screen Saver → Custom → Other**, select **Atlas in Motion** and start a preview. On older versions, search Settings for “Screen Saver”. [Apple’s screen saver guide](https://support.apple.com/guide/mac-help/use-a-screen-saver-mchl4b68853d/mac) covers the controls.

**If macOS blocks the download**, the bundle is locally signed and has no Apple notarization. Check the source before opening it. See [Apple’s guidance about downloaded software](https://support.apple.com/en-us/102445) or [build it locally](#build-it-locally). The [SHA-256 checksum](Downloads/SHA256SUMS) lets you compare the ZIP with this copy of the project.

To remove the saver, select another one first. In Finder press **Shift-Command-G**, enter `~/Library/Screen Savers/` and move **Atlas in Motion.saver** to the Trash.

## Customize with Codex

Open the full project folder in Codex. [AGENTS.md](AGENTS.md) explains the renderer, and the repository includes two [project skills](https://developers.openai.com/codex/skills/). Use either prompt or describe what you want to change.

> `$install-atlas` Install the screen saver for my Mac account and verify that it runs.

> `$modify-atlas` Make the skyline glow a little warmer. Keep the globe as it is and show me previews before installing.

- [install-atlas](.agents/skills/install-atlas/SKILL.md) handles installation, updates, verification, blank previews and removal.
- [modify-atlas](.agents/skills/modify-atlas/SKILL.md) maps the artwork and motion to source files and explains how to check edits at different sizes.

## Build it locally

Use a Mac with a desktop session and Apple Command Line Tools. If needed, run `xcode-select --install` once. Open Terminal in the project folder and run the following command to build, test and install for your account.

```sh
./install.sh
```

The installer verifies the bundle before replacing an older copy and keeps a backup in `~/Library/Application Support/Atlas in Motion/Backups/`. It leaves your screen saver selection and idle time alone.

| Command | Result |
| --- | --- |
| `./build.sh` | Build and test `build/Atlas in Motion.saver` without installing |
| `./build.sh preview` | Render PNGs for 4K, ultrawide and portrait displays |
| `./build.sh test` | Test the current build in an offscreen macOS window |
| `./install.sh --built` | Install the last local build |
| `./install.sh --check` | Verify the installed copy and print its version |
| `./install.sh --remove` | Move the installed copy to the backup folder |
| `./build.sh package` | Rebuild, test and refresh the ZIP and checksum in `Downloads/` |
| `./build.sh movie` | Export a silent 48-second 4K loop at 60 fps with FFmpeg and HEVC VideoToolbox |

The native test checks the first frame, motion, resizing and stopping. It also starts a preview at zero size to reproduce the way macOS loads the module. Run `scripts/test-install.sh` after a build to test updates and removal in a temporary home directory.

## Share a copy

For someone who just wants to use it, send **Atlas-in-Motion-macOS.zip**. Include the full project for someone who wants to edit it. After changing the design, run `./build.sh package` before sharing the new ZIP.

## Artwork and data

The statue and skyline use vector paths. The sky and lighting are procedural. The bundled globe texture was built from [Natural Earth 1:50m land polygons](https://www.naturalearthdata.com/downloads/50m-physical-vectors/50m-land/), which Natural Earth makes available in the [public domain](https://www.naturalearthdata.com/about/terms-of-use/).
