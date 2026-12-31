#!/bin/bash
# Builds dist/Woodshed.app on a Mac with Xcode's command line tools (Apple silicon and Intel in one app).
# and the two Logic plugins inside it. DEPS holds clones of NeuralAmpModelerCore (namcore), Eigen (eigen) and Apple's AudioUnitSDK (AudioUnitSDK).
set -e; cd "$(dirname "$0")"; DEPS=${DEPS:-../deps}; N=$DEPS/namcore; O=build/mac; rm -rf $O dist/Woodshed.app; mkdir -p $O dist
F="-std=c++20 -O3 -DNDEBUG -mmacosx-version-min=11.3 -DNAM_SAMPLE_FLOAT -DNAM_ENABLE_A2_FAST -Isrc -Ithird_party -I$N -I$N/NAM -I$N/Dependencies/nlohmann -isystem $DEPS/eigen"
j=(); for a in arm64 x86_64; do [ $a = arm64 ] && A="-arch arm64 -mcpu=apple-m1" || A="-arch x86_64 -mavx2 -mfma"
  for f in $N/NAM/*.cpp $N/NAM/*/*.cpp; do j+=("clang++ $F $A -w -c $f -o $O/$a.nam_$(echo "${f#$N/}" | tr / _).o"); done
  j+=("clang++ $F $A -fobjc-arc -Wall -Wno-unused-function -c src/mac/main.mm -o $O/$a.main.o" "clang++ $F -arch $a -fobjc-arc -c src/mac/boot.mm -o $O/$a.boot.o" "clang -O2 -w -arch $a -mmacosx-version-min=11.3 -DSTB_VORBIS_NO_STDIO -DSTB_VORBIS_NO_PUSHDATA_API -c third_party/stb_vorbis.c -o $O/$a.vorbis.o")
  U="-I$DEPS/AudioUnitSDK/include"; for f in $DEPS/AudioUnitSDK/src/AudioUnitSDK/*.cpp; do j+=("clang++ $F -std=c++2b $U -arch $a -w -fvisibility=hidden -c $f -o $O/au_$a.$(basename $f).o"); done
  j+=("clang++ $F -std=c++2b $U $A -fobjc-arc -Wall -Wno-unused-function -fvisibility=hidden -c src/mac/plugin.mm -o $O/rig_$a.plugin.o" "clang++ $F -std=c++2b $U $A -fobjc-arc -Wall -Wno-unused-function -fvisibility=hidden -c src/mac/channel.mm -o $O/voc_$a.channel.o"); done
printf '%s\0' "${j[@]}" | xargs -0 -P"$(sysctl -n hw.ncpu)" -n1 sh -c
for a in arm64 x86_64; do clang++ -arch $a -mmacosx-version-min=11.3 -o $O/Woodshed.$a $O/$a.*.o -framework Cocoa -framework WebKit -framework AVFoundation -framework CoreAudio -framework AudioToolbox
  for q in rig:WoodshedRig voc:WoodshedVocal; do clang++ -bundle -arch $a -mmacosx-version-min=11.3 -Wl,-dead_strip -o $O/${q#*:}.$a $O/${q%:*}_$a.*.o $O/au_$a.*.o $O/$a.nam_*.o $O/$a.vorbis.o -framework Cocoa -framework WebKit -framework CoreAudio -framework AudioToolbox -framework AudioUnit -framework CoreMIDI; done; done
C=dist/Woodshed.app/Contents; mkdir -p $C/MacOS $C/Resources/data/kits; lipo -create $O/Woodshed.arm64 $O/Woodshed.x86_64 -output $C/MacOS/Woodshed; strip -x $C/MacOS/Woodshed
cat ui/desk.js ui/grooves.js ui/sync.js ui/band.js ui/drums.js ui/vocal.js ui/links.js ui/rig.js ui/bridge.js > build/app.js; python3 art/pack.py; python3 ui/plugin.py; python3 ui/channel.py; cp build/app.js build/vocal.js build/art?.js ui/bridge.js src/mac/Woodshed.icns $C/Resources/
cp data/*.nam data/*.f32 $C/Resources/data/; cp data/kits/*.ogg data/kits/*.idx $C/Resources/data/kits/; cp -R licenses LICENSE $C/Resources/; cp src/mac/Info.plist $C/; printf 'APPL????' > $C/PkgInfo
B="$C/Resources/Woodshed Rig.component/Contents"; mkdir -p "$B/MacOS" "$B/Resources/data"; lipo -create $O/WoodshedRig.arm64 $O/WoodshedRig.x86_64 -output "$B/MacOS/WoodshedRig"; strip -x "$B/MacOS/WoodshedRig"
cp src/mac/PluginInfo.plist "$B/Info.plist"; cp build/art?.js build/plugin.html ui/rig.js "$B/Resources/"; cp data/*.nam data/*.f32 "$B/Resources/data/"; codesign --force -s - "$C/Resources/Woodshed Rig.component"
V="$C/Resources/Woodshed Vocal.component/Contents"; mkdir -p "$V/MacOS" "$V/Resources"; lipo -create $O/WoodshedVocal.arm64 $O/WoodshedVocal.x86_64 -output "$V/MacOS/WoodshedVocal"; strip -x "$V/MacOS/WoodshedVocal"; cp src/mac/ChannelInfo.plist "$V/Info.plist"; cp build/channel.html "$V/Resources/"; codesign --force -s - "$C/Resources/Woodshed Vocal.component"
codesign --force -s - dist/Woodshed.app; codesign --verify --strict --deep dist/Woodshed.app; lipo -info $C/MacOS/Woodshed "$B/MacOS/WoodshedRig" "$V/MacOS/WoodshedVocal"; du -sh dist/Woodshed.app
