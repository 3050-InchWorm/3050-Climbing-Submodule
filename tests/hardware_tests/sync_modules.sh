#!/bin/sh
# Copies the robot's modules (*.h, *.cpp) from Final_Climbing_Code into
# src/ so this sketch tests the current code. Run before every upload.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SKETCH="$HERE/../../Final_Climbing_Code"

if [ ! -f "$SKETCH/config.h" ]; then
    echo "ERROR: cannot find $SKETCH/config.h" >&2
    exit 1
fi

rm -rf "$HERE/src"
mkdir "$HERE/src"
cp "$SKETCH"/*.h "$SKETCH"/*.cpp "$HERE/src/"

echo "Copied into $HERE/src:"
ls "$HERE/src"
