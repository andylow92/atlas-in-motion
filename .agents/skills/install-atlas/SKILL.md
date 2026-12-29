---
name: install-atlas
description: Install, update, verify, troubleshoot or remove the Atlas in Motion macOS screen saver for the current account. Use for the native saver and its preview, including blank screens.
---

# Install Atlas in Motion

Run commands from the Atlas in Motion project root. If asked only for instructions, share the [download and installation steps](../../../README.md#install-on-a-mac) without changing the Mac.

## Install or update

1. Confirm this is a Mac. Check for an existing copy with `./install.sh --check`. A missing installation is normal on first use.
2. For a source checkout with Apple Command Line Tools, run `./install.sh`. This compiles and tests the source, then installs into the current user's Library. For an explicitly requested build that you just tested in this checkout, `./install.sh --built` reuses it. Report any backup location printed during an update.
3. Without development tools, run `(cd Downloads && shasum -a 256 -c SHA256SUMS)`. If it matches, direct the user to expand the ZIP and open **Atlas in Motion.saver** for their account. Stop on a checksum mismatch. The ZIP is ad-hoc signed. Leave any security approval to the user and follow [Apple’s guidance](https://support.apple.com/en-us/102445).
4. Confirm with `./install.sh --check`. Tell the user how to select Atlas in Motion and preview it in their Mac’s screen saver settings. A verified installation and a selected screen saver are separate outcomes.

## Troubleshooting and removal

- For an old thumbnail, close and reopen the screen saver settings. On a development Mac run `./build.sh test "$HOME/Library/Screen Savers/Atlas in Motion.saver"` to check the installed view for visible frames, animation and correct resizing. Report the first failing step.
- For an explicit removal request, run `./install.sh --remove`. Verify that the exact file is absent and report where the backup was saved. If the script reports an unrelated item, leave it in place.
- Use only the current account. Leave security policy, quarantine flags, idle time, password settings and other savers alone.
