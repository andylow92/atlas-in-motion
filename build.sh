#!/bin/bash
# Builds and tests in this checkout. Only install.sh changes a user's Library.
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-saver}
case "$mode" in
    saver|preview|package|test|movie) ;;
    *) echo "Use ./build.sh [saver|preview|package|test [bundle]|movie]" >&2; exit 1 ;;
esac
if [[ $(uname -s) != Darwin ]] || ! xcrun --find clang++ >/dev/null 2>&1; then
    echo "Use a Mac with Apple's Command Line Tools. To install them, run xcode-select --install." >&2
    exit 1
fi
mkdir -p build
work=$(mktemp -d "$PWD/build/.atlas.XXXXXX")
trap 'rm -rf "$work"' EXIT
base='Atlas in Motion.saver'
bundle="$work/$base"
flags=(-fobjc-arc -O3 -std=c++17 -Wall -mmacosx-version-min=12.0 -framework CoreGraphics
       -framework Foundation -framework Metal -framework MetalKit -framework QuartzCore)
test_bundle() {
    codesign --verify --strict --all-architectures "$1"
    xcrun clang++ "${flags[@]}" -framework Cocoa -framework ScreenSaver Source/CheckSaver.mm -o "$work/check"
    "$work/check" "$1"
}
if [[ $mode == test ]]; then
    test_bundle "${2:-build/$base}"
    exit 0
fi
xcrun clang++ "${flags[@]}" -framework ImageIO Source/Renderer.mm Source/RenderMovie.mm -o "$work/render"
if [[ $mode == preview ]]; then
    "$work/render" Source/Resources 3840 2160 60 0 1 build/atlas.png
    "$work/render" Source/Resources 3440 1440 60 5 1 build/ultrawide.png
    "$work/render" Source/Resources 1800 2880 60 9 1 build/portrait.png
    echo "Saved three PNG previews in build/."
    exit 0
fi
if [[ $mode == movie ]]; then
    command -v ffmpeg >/dev/null || { echo "Install FFmpeg for the optional movie export." >&2; exit 1; }
    # The final frame is 1/60 s before the loop point. There is no repeated hold.
    "$work/render" Source/Resources 3840 2160 60 0 2880 |
        ffmpeg -loglevel warning -f rawvideo -pix_fmt bgra -s 3840x2160 -framerate 60 -i - \
          -vf "scale=iw:ih:in_range=pc:out_range=tv:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=p010le" \
          -an -c:v hevc_videotoolbox -profile:v main10 -q:v 69 -tag:v hvc1 -g 240 \
          -bsf:v hevc_metadata=level=5.1:colour_primaries=1:transfer_characteristics=13:matrix_coefficients=1:video_full_range_flag=0 \
          -metadata title="Atlas in Motion" "$work/master.mp4"
    # Match the MP4 container tags to the sRGB transfer function in the HEVC stream.
    ffmpeg -loglevel warning -i "$work/master.mp4" -c copy -tag:v hvc1 -colorspace bt709 \
       -color_trc iec61966-2-1 -color_primaries bt709 -movflags +write_colr+faststart "$work/final.mp4"
    mv "$work/final.mp4" "build/Atlas in Motion 4K.mp4"
    exit 0
fi

res="$bundle/Contents/Resources"
mkdir -p "$bundle/Contents/MacOS" "$res"
cp Source/Info.plist "$bundle/Contents/"
cp Source/Resources/{Atlas.metal,ATFrame.h,Geography.png} "$res/"
xcrun clang++ "${flags[@]}" -framework CoreVideo -framework Cocoa -framework ScreenSaver \
    -arch arm64 -arch x86_64 -bundle Source/Renderer.mm Source/ScreenSaver.mm \
    -o "$bundle/Contents/MacOS/AtlasInMotion"
"$work/render" Source/Resources 3840 2160 60 0 1 "$work/still.png"
sips -Z 1920 "$work/still.png" --out "$res/thumbnail@2x.png" >/dev/null
sips -Z 960 "$work/still.png" --out "$res/thumbnail.png" >/dev/null
codesign --force --sign - "$bundle"
test_bundle "$bundle"
if [[ -e "build/$base" ]]; then mv "build/$base" "$work/previous.saver"; fi
mv "$bundle" "build/$base"
echo "Verified build/$base"
if [[ $mode == package ]]; then
    archive='Atlas-in-Motion-macOS.zip'
    mkdir -p Downloads "$work/Atlas in Motion" "$work/unpacked"
    ditto --norsrc "build/$base" "$work/Atlas in Motion/$base"
    cp docs/Install.txt LICENSE "$work/Atlas in Motion/"
    ditto -c -k --norsrc --keepParent "$work/Atlas in Motion" "$work/$archive"
    ditto -x -k "$work/$archive" "$work/unpacked"
    unpacked="$work/unpacked/Atlas in Motion/$base"
    codesign --verify --strict --all-architectures "$unpacked"
    diff -qr "build/$base" "$unpacked"
    cmp LICENSE "$work/unpacked/Atlas in Motion/LICENSE"
    mv "$work/$archive" Downloads/
    (cd Downloads && shasum -a 256 "$archive" > SHA256SUMS)
    echo "Ready to share Downloads/$archive"
fi
