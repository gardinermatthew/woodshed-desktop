#!/bin/bash
# Builds dist/Woodshed.app on a Mac with Xcode's command line tools (Apple silicon and Intel in one app).
# DEPS holds a clone of NeuralAmpModelerCore (namcore) and Eigen's headers (eigen).
set -e; cd "$(dirname "$0")"; DEPS=${DEPS:-../deps}; N=$DEPS/namcore; O=build/mac; rm -rf $O dist/Woodshed.app; mkdir -p $O dist
F="-std=c++20 -O3 -DNDEBUG -mmacosx-version-min=11.3 -DNAM_SAMPLE_FLOAT -DNAM_ENABLE_A2_FAST -Isrc -Ithird_party -I$N -I$N/NAM -I$N/Dependencies/nlohmann -isystem $DEPS/eigen"
j=(); for a in arm64 x86_64; do [ $a = arm64 ] && A="-arch arm64 -mcpu=apple-m1" || A="-arch x86_64 -mavx2 -mfma"
  for f in $N/NAM/*.cpp $N/NAM/*/*.cpp; do j+=("clang++ $F $A -w -c $f -o $O/$a.nam_$(echo "${f#$N/}" | tr / _).o"); done
  j+=("clang++ $F $A -fobjc-arc -Wall -Wno-unused-function -c src/mac/main.mm -o $O/$a.main.o" "clang++ $F -arch $a -fobjc-arc -c src/mac/boot.mm -o $O/$a.boot.o" "clang -O2 -w -arch $a -mmacosx-version-min=11.3 -DSTB_VORBIS_NO_STDIO -DSTB_VORBIS_NO_PUSHDATA_API -c third_party/stb_vorbis.c -o $O/$a.vorbis.o"); done
printf '%s\0' "${j[@]}" | xargs -0 -P"$(sysctl -n hw.ncpu)" -I{} sh -c '{}'
for a in arm64 x86_64; do clang++ -arch $a -mmacosx-version-min=11.3 -o $O/Woodshed.$a $O/$a.*.o -framework Cocoa -framework WebKit -framework AVFoundation -framework CoreAudio -framework AudioToolbox; done
C=dist/Woodshed.app/Contents; mkdir -p $C/MacOS $C/Resources/data/kits; lipo -create $O/Woodshed.arm64 $O/Woodshed.x86_64 -output $C/MacOS/Woodshed; strip -x $C/MacOS/Woodshed
cat ui/desk.js ui/grooves.js ui/drums.js ui/links.js ui/rig.js ui/bridge.js > build/app.js; python3 art/pack.py; cp build/app.js build/art?.js ui/bridge.js src/mac/Woodshed.icns $C/Resources/
cp data/*.nam data/*.f32 $C/Resources/data/; cp data/kits/*.ogg data/kits/*.idx $C/Resources/data/kits/; cp -R licenses LICENSE $C/Resources/; cp src/mac/Info.plist $C/; printf 'APPL????' > $C/PkgInfo
codesign --force --deep -s - dist/Woodshed.app; codesign --verify --strict dist/Woodshed.app; lipo -info $C/MacOS/Woodshed; du -sh dist/Woodshed.app
