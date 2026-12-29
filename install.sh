#!/bin/bash
# Install in the current account. Leave screen saver choice and timing to macOS.
set -euo pipefail
cd "$(dirname "$0")"
fail() { printf '%s\n' "$*" >&2; exit 1; }
usage() { echo "Use ./install.sh [--built|--check|--remove]"; }
[[ $# -le 1 ]] || { usage; exit 1; }
action=${1:-build}
case "$action" in
    --help|-h) usage; exit 0 ;;
    build|--built|--check|--remove) ;;
    *) usage; exit 1 ;;
esac
[[ $(uname -s) == Darwin ]] || fail "Atlas in Motion requires macOS."
[[ $EUID -ne 0 && ${HOME:-} == /* && "$HOME" != / ]] || fail "Run as your own user, without sudo."

name='Atlas in Motion.saver'
parent="$HOME/Library/Screen Savers"
target="$parent/$name"
source="$PWD/build/$name"
backup_root="$HOME/Library/Application Support/Atlas in Motion/Backups"
backup=''
identity() {
    [[ ! -L "$1" && -d "$1" ]] &&
        [[ $(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$1/Contents/Info.plist" 2>/dev/null) == local.atlas.inmotion ]]
}
verify() {
    identity "$1" && [[ -x "$1/Contents/MacOS/AtlasInMotion" ]] &&
        codesign --verify --strict --all-architectures "$1"
}
report() {
    version=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$target/Contents/Info.plist")
    printf 'Verified Atlas in Motion %s at %s\n' "$version" "$target"
}
save_previous() {
    mkdir -p "$backup_root"
    backup=$(mktemp -d "$backup_root/$(date +%Y%m%d-%H%M%S).XXXXXX")/"$name"
    mv "$target" "$backup"
    printf 'Previous copy saved at %s\n' "$backup"
}

if [[ $action == --check ]]; then
    verify "$target" || fail "No verified installation at $target."
    report
    exit 0
fi
if [[ -e "$target" || -L "$target" ]]; then
    identity "$target" || fail "An unrelated item or a link exists at $target. Left it untouched."
fi
if [[ $action == --remove ]]; then
    [[ -d "$target" ]] || { echo "Atlas in Motion is already absent."; exit 0; }
    save_previous
    echo "Removed Atlas in Motion from your screen savers."
    exit 0
fi
if [[ $action == build ]]; then bash ./build.sh saver; fi
verify "$source" || fail "Missing or invalid build. Run ./build.sh first."
if [[ -d "$target" ]] && diff -qr "$source" "$target" >/dev/null && verify "$target"; then
    report
    exit 0
fi
mkdir -p "$parent"
stage=$(mktemp -d "$parent/.atlas.XXXXXX")
trap 'rm -rf "$stage"' EXIT
ditto "$source" "$stage/$name"
verify "$stage/$name" || fail "The staged bundle failed verification."
if [[ -d "$target" ]]; then save_previous; fi
if ! mv "$stage/$name" "$target" || ! verify "$target"; then
    if [[ -d "$target" && ! -L "$target" ]]; then mv "$target" "$stage/failed.saver"; fi
    if [[ -n "$backup" ]]; then mv "$backup" "$target"; fi
    fail "Could not install Atlas in Motion. Check the screen saver folder."
fi
report
echo "Select Atlas in Motion in the Mac screen saver settings."
