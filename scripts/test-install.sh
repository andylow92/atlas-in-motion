#!/bin/bash
# Exercise the installer only in a simulated home folder.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ -d "build/Atlas in Motion.saver" ]] || { echo "Run ./build.sh first." >&2; exit 1; }
work=$(mktemp -d "${TMPDIR:-/tmp}/atlas-install.XXXXXX")
trap 'rm -rf "$work"' EXIT
export HOME="$work/Test User"
mkdir -p "$HOME"
name="Atlas in Motion.saver"
target="$HOME/Library/Screen Savers/$name"
backups="$HOME/Library/Application Support/Atlas in Motion/Backups"
should_fail() {
    if "$@"; then echo "Unexpected success for $*" >&2; exit 1; fi
}
should_fail ./install.sh --check
./install.sh --built
./install.sh --check
diff -qr "build/$name" "$target"
./install.sh --built
[[ ! -e "$backups" ]]
printf 'older version\n' > "$target/Contents/Resources/Atlas.metal"
should_fail ./install.sh --check
./install.sh --built
grep -qx 'older version' "$backups"/*/"$name/Contents/Resources/Atlas.metal"
diff -qr "build/$name" "$target"
./install.sh --remove
[[ ! -e "$target" ]]
./install.sh --remove
mkdir "$target"
touch "$target/other"
should_fail ./install.sh --built
should_fail ./install.sh --remove
[[ -e "$target/other" ]]
mv "$target" "$work/unrelated"
ln -s "$work/unrelated" "$target"
should_fail ./install.sh --built
[[ -L "$target" && -f "$target/other" ]]
echo "Installer tests passed in the temporary home."
