#!/bin/bash
# Installs Slidewinder for the current user. No admin password, no login, nothing sent anywhere.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
[ -d "$HERE/Slidewinder.vst3" ] || [ ! -d "$HERE/build/Slidewinder.vst3" ] || HERE="$HERE/build"
DEST="$HOME/Library/Audio/Plug-Ins/VST3"
[ -d "$HERE/Slidewinder.vst3" ] || { echo "Slidewinder.vst3 is not next to this script. Unzip the whole folder first."; exit 1; }
mkdir -p "$DEST"
rm -rf "$DEST/Slidewinder.vst3"
cp -R "$HERE/Slidewinder.vst3" "$DEST/"
chmod +x "$DEST/Slidewinder.vst3/Contents/MacOS/Slidewinder"
xattr -cr "$DEST/Slidewinder.vst3"                          # clears the "downloaded from the internet" flag on this plugin only
codesign --force --sign - "$DEST/Slidewinder.vst3"          # signs it locally on this Mac
codesign --verify "$DEST/Slidewinder.vst3" && echo "Installed. In Live: Settings > Plug-Ins > turn on VST3 System Folders, then Rescan."
