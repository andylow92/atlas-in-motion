# Atlas in Motion

A native macOS screen saver. Atlas holds a rotating globe above a gold Art Deco skyline as stars drift across a midnight-blue sky.

**[Download for Mac](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip)** · [Install](#install-on-a-mac) · [Customize with Codex](#customize-with-codex) · [MIT license](LICENSE)

## Preview

[![Animation of the globe turning in Atlas’s hands as gold lights trace the skyline](docs/atlas.webp)](docs/atlas-4k.webp)

The animation shows one 16-second turn of the globe. The screen saver runs offline and renders live with Metal. The skyline spreads out on wide displays and folds in on narrow ones to keep the globe round.

**Full-resolution previews** &nbsp; [4K landscape](docs/atlas-4k.webp) · [Ultrawide](docs/ultrawide.webp) · [Portrait](docs/portrait.webp)

## Install on a Mac

You’ll need macOS 12 or later and a Mac with Metal support. The same download works on Apple silicon and Intel Macs.

1. Download and open [Atlas-in-Motion-macOS.zip](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip). If you downloaded the whole project, open the ZIP in the project’s **Downloads** folder.
2. Double-click **Atlas in Motion.saver** in the extracted folder and install for your account.
3. In **System Settings → Wallpaper → Screen Saver → Custom → Other**, select **Atlas in Motion** and start a preview. On older versions, search Settings for “Screen Saver”. [Apple’s screen saver guide](https://support.apple.com/guide/mac-help/use-a-screen-saver-mchl4b68853d/mac) covers the controls.

**If macOS blocks the download**, check the source before opening it. The bundle is locally signed and has no Apple notarization. See [Apple’s guidance about downloaded software](https://support.apple.com/en-us/102445) or [build it locally](#build-it-locally). The [latest release](https://github.com/andylow92/atlas-in-motion/releases/latest) includes a SHA-256 checksum for the ZIP.

To remove the saver, select another one first. In Finder press **Shift-Command-G**, enter `~/Library/Screen Savers/` and move **Atlas in Motion.saver** to the Trash.

## Customize with Codex

[Download the full project](https://github.com/andylow92/atlas-in-motion/archive/refs/heads/main.zip), unzip it and open the folder in Codex. [AGENTS.md](AGENTS.md) explains the renderer. The repository includes two [project skills](https://developers.openai.com/codex/skills/) you can try with these prompts.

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

Share the [Mac download](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip) or send the [project page](https://github.com/andylow92/atlas-in-motion) to someone who wants to edit it. After changing the design, run `./build.sh package` to create a new ZIP with the installation guide and license.

## Artwork and data

The statue and skyline use vector paths. The sky and lighting are procedural. The bundled globe texture was built from [Natural Earth 1:50m land polygons](https://www.naturalearthdata.com/downloads/50m-physical-vectors/50m-land/), which Natural Earth makes available in the [public domain](https://www.naturalearthdata.com/about/terms-of-use/).

## License

Atlas in Motion is available under the [MIT license](LICENSE).
