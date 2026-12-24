#!/bin/bash
# Headers of libmeegotouch 0.25.10-1 (the PR1.3 version) into match/meegotouch/, laid over the
# older SDK ones: every header the SDK installs, plus regenerated style and model data headers.
set -e
cd "$(dirname "$0")"
REPO=${1:-$HOME/MeeGo/libmeegotouch}
MADDE=${MADDE:-$HOME/QtSDK/Madde}
SDK=$MADDE/sysroots/harmattan_sysroot_10.2011.34-1_slim/usr/include/meegotouch
MGEN=$(ls $MADDE/tools/*/bin/mgen | head -1)
mkdir -p meegotouch build-headers
cp -r "$SDK/." meegotouch/   # the <MFoo> headers include their neighbours
git -C "$REPO" archive 0.25.10-1 src | tar x -C build-headers
find build-headers/src -name '*.h' | while read -r h; do
  b=$(basename "$h"); case $h in */src/include/*|*/.gen/*|*/tests/*|*stub*) continue;; esac
  if [ -e "$SDK/$b" ]; then cp "$h" meegotouch/; fi
done
cd meegotouch
for h in *style.h *model.h; do
  k=model; [[ $h == *style.h ]] && k=style
  if [ -e "$SDK/${h%.h}data.h" ]; then "$MGEN" --$k "$h" . >/dev/null; fi
done
ls | wc -l
