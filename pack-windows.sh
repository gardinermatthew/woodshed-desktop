#!/bin/bash
# Puts dist/Woodshed.exe, the readme, licences and source into Woodshed-Windows.zip (first argument: where to write it)
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); W=$T/Woodshed; mkdir -p $W/source; cp dist/Woodshed.exe dist/WebView2Loader.dll $W/; cp src/README-Windows.txt $W/README.txt; cp -R licenses $W/; cp LICENSE $W/licenses/GPL-3.0.txt
git ls-files -co --exclude-standard -- . ':!data' ':!test' ':!.github' | xargs -d '\n' cp --parents -t $W/source; (cd $T; rm -f w.zip; zip -qr w.zip Woodshed); mv $T/w.zip "$1"; rm -rf $T; ls -la "$1"
