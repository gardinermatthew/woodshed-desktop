#!/bin/bash
# Builds Woodshed.exe on Linux with mingw-w64. DEPS holds clones of NeuralAmpModelerCore (namcore) and Steinberg's ASIO SDK (asio); needs libeigen3-dev.
set -e; cd "$(dirname "$0")"; DEPS=${DEPS:-../deps}; N=$DEPS/namcore; CXX=x86_64-w64-mingw32-g++-posix; mkdir -p build dist
F="-std=c++20 -O3 -DNDEBUG -DUNICODE -D_UNICODE -DNOMINMAX -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNAM_SAMPLE_FLOAT -DNAM_ENABLE_A2_FAST -Ithird_party -I$DEPS/asio/common -I$N -I$N/NAM -I$N/Dependencies/nlohmann -isystem build/eig"
A="-mavx2 -mfma -Wa,-muse-unaligned-vector-move" # mingw doesn't keep the stack 32-byte aligned on Win64, so aligned moves would crash
mkdir -p build/eig; ln -sfn /usr/include/eigen3/Eigen build/eig/Eigen; ln -sfn /usr/include/eigen3/unsupported build/eig/unsupported
j=(); for f in $N/NAM/*.cpp $N/NAM/*/*.cpp; do o=build/nam_$(echo "${f#$N/}" | tr / _).o; [ -f $o ] || j+=("$CXX $F $A -c $f -o $o"); done
j+=("$CXX $F $A -Wall -Wno-unknown-pragmas -Wno-misleading-indentation -c src/main.cpp -o build/main.o" "$CXX $F -c src/boot.cpp -o build/boot.o" "${CXX/g++/gcc} -O2 -w -DSTB_VORBIS_NO_STDIO -DSTB_VORBIS_NO_PUSHDATA_API -c third_party/stb_vorbis.c -o build/stb_vorbis.o")
printf '%s\0' "${j[@]}" | xargs -0 -P"$(nproc)" -I{} sh -c '{}'
cat ui/desk.js ui/grooves.js ui/sync.js ui/band.js ui/drums.js ui/vocal.js ui/links.js ui/rig.js ui/bridge.js > build/app.js; python3 art/pack.py; python3 ui/channel.py # pictures are made by art/pedals.py and art/gear.py
(cd src && x86_64-w64-mingw32-windres app.rc -O coff -o ../build/res.o)
$CXX -municode -mwindows -static -s -o dist/Woodshed.exe build/*.o -lole32 -loleaut32 -luuid -lcomdlg32 -lshell32 -ladvapi32 -ldwmapi -lwinmm -lgdi32 -luser32
cp third_party/WebView2Loader.dll dist/; ls -la dist
