# Building Super Mario War for Xbox

## Current upstream game (XODK / SDL3)

Build from the repository root. The target compiles the fork's own game source and uses XODK v0.1.13, its SDL3, SDL_image, SDL_mixer and NXDK-derived Xbox drivers. XODK ships its own runtime and prebuilt libraries. The build uses LLVM 21 and downloads a checksum-verified SDK and upstream's toml11 v4.4.0 dependency to a user cache.

On Linux x86-64, install LLVM 21 with LLD and LLVM tools, GNU make, Git, Python 3, and curl. Set `XODK_LLVM` to the LLVM installation prefix if the SDK cannot find it. On Windows, run the same commands in an MSYS2 MINGW64 shell with those host utilities and a native C++ compiler. Set `XODK_LLVM` to the extracted LLVM 21 Windows distribution, using an MSYS path without spaces. The script builds the XODK host converter locally on Windows.

```sh
bash xbox/build-current.sh
git submodule update --init --depth 1 -- data
python3 xbox/stage-current.py ../SuperMarioWar-Xbox
```

Copy the assembled folder to your Xbox HDD and launch `default.xbe`. Use a fresh destination for each assembly. The game data stays in the local submodule and assembled folder. The code-only build finishes at `build-xbox/xbox/default.xbe`.

The Xbox target uses a 640×480 RGB565 screen to fit the game, sounds and map surfaces into retail console memory. It sets gamepad defaults before the upstream configuration reader loads saved bindings. A jumps and confirms, B cancels, and the D-pad navigates. LT + RT + Back + Black requests a console reboot. Settings use the title's save folder.

## NXDK compatibility build

The previous Xbox port and its source history are preserved here. Its lock uses XboxDev/nxdk commit `848bc0e9b4cfbc07905b95acd63d7a08f82f89dc`. This build reconstructs the older SDL2 game revision that the original port targets. Its native Windows and macOS double-click launchers are in this directory. See the [compatibility build and controls](README.md).

## Following upstream

The root source and `data` gitlink follow [mmatyas/supermariowar](https://github.com/mmatyas/supermariowar). Merge future upstream changes into `main`, review new asset paths and the small platform hooks in `src/`, and build the current game again. Xbox-specific sources, dependencies and build recipes live under `xbox/`. The asset audit checks the published tree and fork additions while allowing inherited upstream history.

[XODK v0.1.13](https://github.com/kooscode/xodk/releases/tag/v0.1.13) · [XODK component credits](https://github.com/kooscode/xodk/blob/v0.1.13/THIRD_PARTY.md) · [NXDK revision](https://github.com/XboxDev/nxdk/commit/848bc0e9b4cfbc07905b95acd63d7a08f82f89dc)
