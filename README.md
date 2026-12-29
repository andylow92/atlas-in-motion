# Atlas in Motion — Rotating globe screensaver for macOS

Atlas in Motion is a free, open-source **animated Mac screen saver**. A gold statue of Atlas holds a rotating 3D globe of Earth above an Art Deco skyline as stars drift across a midnight-blue sky.

**[Download for Mac](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip)** · [Install](#install-on-a-mac) · [AI agents and automation](#ai-agents-and-automation) · [Customize with Codex](#customize-with-codex) · [MIT license](LICENSE)

The native `.saver` runs offline on Apple silicon and Intel Macs with **macOS 12 or later** and Metal support. The prebuilt download needs no developer tools.

## Preview

[![Animated Mac screensaver showing a gold and blue Earth spinning in Atlas’s hands above a starlit city](docs/atlas.webp)](docs/atlas-4k.webp)

The preview shows one 16-second rotation. On your Mac, Metal renders the globe, its orbiting light and the star field in real time. The skyline spreads out on ultrawide monitors and folds in on portrait displays so Earth stays round.

**Full-resolution previews** &nbsp; [4K landscape](docs/atlas-4k.webp) · [Ultrawide](docs/ultrawide.webp) · [Portrait](docs/portrait.webp)

## Mac compatibility

| Feature | Details |
| --- | --- |
| Installation | Native macOS screen saver, `Atlas in Motion.saver`, selectable in System Settings |
| Hardware | One universal download for Apple silicon (`arm64`) and Intel (`x86_64`) Macs with Metal |
| Displays | Retina scaling with automatic resizing, tested at 4K, 5K, ultrawide and portrait resolutions |
| Animation | Targets 60 fps in normal use and 30 fps in previews and Low Power Mode |
| Connectivity | Works offline after installation, with no account or API key |

## Install on a Mac

1. Download and open [Atlas-in-Motion-macOS.zip](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip). If you downloaded the whole project, open the ZIP in the project’s **Downloads** folder.
2. Double-click **Atlas in Motion.saver** in the extracted folder and install for your account.
3. In **System Settings → Wallpaper → Screen Saver → Custom → Other**, select **Atlas in Motion** and start a preview. On older versions, search Settings for “Screen Saver”. [Apple’s screen saver guide](https://support.apple.com/guide/mac-help/use-a-screen-saver-mchl4b68853d/mac) covers the controls.

**If macOS blocks the download**, check the source before opening it. The bundle is locally signed and has no Apple notarization. See [Apple’s guidance about downloaded software](https://support.apple.com/en-us/102445) or [build it locally](#build-it-locally). The [latest release](https://github.com/andylow92/atlas-in-motion/releases/latest) includes a SHA-256 checksum for the ZIP.

To remove the saver, select another one first. In Finder press **Shift-Command-G**, enter `~/Library/Screen Savers/` and move **Atlas in Motion.saver** to the Trash.

## AI agents and automation

To check whether this rotating Earth screensaver fits a particular Mac, see the [animated preview](#preview) and [compatibility table](#mac-compatibility). Use the [latest release](https://github.com/andylow92/atlas-in-motion/releases/latest) for installation or the [source ZIP](https://github.com/andylow92/atlas-in-motion/archive/refs/heads/main.zip) for the renderer, build scripts and agent skills.

| Resource | What to use it for |
| --- | --- |
| [Latest release metadata (JSON)](https://api.github.com/repos/andylow92/atlas-in-motion/releases/latest) | Read `tag_name` and use the `browser_download_url` of the asset named `Atlas-in-Motion-macOS.zip`. |
| [Mac ZIP](https://github.com/andylow92/atlas-in-motion/releases/latest/download/Atlas-in-Motion-macOS.zip) and [SHA256SUMS](https://github.com/andylow92/atlas-in-motion/releases/latest/download/SHA256SUMS) | Download both files into the same folder and run `shasum -a 256 -c SHA256SUMS` there to check the ZIP. |
| [Plain Markdown README](https://raw.githubusercontent.com/andylow92/atlas-in-motion/main/README.md) and [AGENTS.md](AGENTS.md) | Read the installation steps, source layout and tests before working on the project. |

## Customize with Codex

Open the full project folder in Codex to use the two included [project skills](https://developers.openai.com/codex/skills/).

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
