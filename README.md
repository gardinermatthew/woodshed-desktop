# Woodshed Desktop

The desktop version of [Woodshed](https://playwoodshed.app): the practice app, plus a guitar rig, a drummer and practice clips from links. For Windows (ASIO) and Mac (Core Audio).

- `src/core.h` settings and commands, shared; `src/*.h` amps, pedals, looper, reverb, rotary speaker and drums, also shared
- `src/main.cpp`, `src/asio_host.h`, `src/webview.h` Windows; `src/mac/` Mac, including two Audio Units for Logic Pro: `plugin.mm`, the rig, and `channel.mm`, the vocal strip (its sound is `src/channel.h`)
- `src/channel.h` the vocal strip, used by the app's Vocal screen and the Mac plug-in
- `ui/` the screens, added to playwoodshed.app inside the app's own window
- `art/` draws the pedals, amps and drums; `data/` amp captures, cabs and drum kits

## Building

Mac: put clones of [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore), [Eigen](https://gitlab.com/libeigen/eigen) and Apple's [AudioUnitSDK](https://github.com/apple/AudioUnitSDK) in `../deps/namcore`, `../deps/eigen` and `../deps/AudioUnitSDK`, then run `./build-mac.sh`. GitHub does the same on every push (`.github/workflows/mac.yml`).

Windows, from Linux: the same, plus Steinberg's ASIO SDK in `../deps/asio`, then `./build.sh`.

## License

GNU GPL v3 (`LICENSE`). Credits for the amps, cabs, drums and libraries are in `licenses/`. ASIO is a trademark of Steinberg Media Technologies GmbH. Product names belong to their owners, who have nothing to do with this app.
