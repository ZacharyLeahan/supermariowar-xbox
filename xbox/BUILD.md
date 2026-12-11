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

The release XBE can use the extra RAM on upgraded consoles. For release testing, run that same XBE in 64 MiB xemu and on upgraded hardware. To exercise the 64 MiB cap on an upgraded Xbox, use a separate clean build directory with `bash xbox/build-current.sh XODK_MEMORY_128MB=no XODK_BUILD_DIR=build-xbox-64`.

The Xbox target uses a 640×480 RGB565 screen to fit the game, sounds and map surfaces into retail console memory. It sets gamepad defaults before the upstream configuration reader loads saved bindings. A jumps and confirms, B cancels, and the D-pad navigates. LT + RT + Back + Black requests a console reboot. Settings use the title's save folder.

The Original Xbox CI job runs the build from a fresh checkout, checks the SMW2 certificate title ID, and uploads the executable as a workflow artifact. Players can download the copy-ready ZIP from [Xbox releases](https://github.com/ZacharyLeahan/supermariowar-xbox/releases/latest).

### Controller recovery test on original hardware

1. In the lobby, compare the icons beneath the four portraits with the connected pads. Unplug a bot or empty slot's pad. Its icon should change to a dash while its player type stays the same.
2. Set four humans, start a match and note their characters and scores. Hold Right on player 2 and unplug that pad. The match and timer should stop. Unplug player 4 while the recovery dialog is open.
3. Reconnect player 4 first. Press and release A on that pad. Player 2 should still be listed and the match should remain paused. Reconnect player 2 while holding Start. Release it, then press Start again.
4. Confirm both players still control their original characters, the scores are intact, and player 2 is stationary. The confirmation should neither jump nor open the pause menu. Repeat with one human and bots and verify that unplugging a bot's pad during play leaves the match running.

5. In the same four-human match, time a three-second unplug on several pads. Include an analog trigger and a visibly bound direction. Detach P2–P4, then time a three-second unplug on P1. Capture the dialog with all four ports missing. Reattach and confirm each player individually. Check the timer, scores and character controls after the last confirmation.

**Original Xbox results, December 11, 2026**

With four identical controllers and existing settings, build `98c79fb2` identified an unplug of physical P2 as “P4: Connect port 2”. The corrected build used physical ports to resolve ambiguous saved controller identities. Tested commit `edf2378de68aac2789a79de02d0a3fcfcdfd7b9d`, XBE SHA-256 `1aefd9c0267bbc246ce2ea09d4d630a0a1e236fd1f1309aec79785b1b8c947d5`. The deployed XBE was read back and compared before launch.

| Physical Xbox case | Game observation |
| --- | --- |
| P4 bot in lobby and in play | The fourth icon changed to a dash and back. Its Bot label persisted. A one-human match continued and a bot scored during the disconnect. |
| P2 out with Right held, then P4 out | Both ports appeared under their correct player numbers. P4 reconnected and confirmed first. Only P2 remained in the dialog and the timer held at 897. |
| P2 Start at reconnect | The dialog persisted through the attempted hold and release. A fresh Start resumed at 896, with four zero scores, P2 on the same platform and no visible jump or second pause. The KVM clears held input on reconnect, so the game receiving the original Start hold is unverified. |
| Repeated three-second removals | P2 with RT and Left, P3 with A, and P4 with Left each prompted for the correct player and resumed after confirmation. P2 stayed in place after the movement cycle. RT alone had no independently verified effect. |
| All pads out | The game listed all four ports at 873. P1 returned on its dongle timer. Confirming P1, P4 and P3 left only P2 missing. P2 confirmed and the clock resumed at 872 with the scores still 0–0–0–1. Individual directional inputs exercised Osmu, AntiGuy, Zero and Yoshi in their original slots. |

For each removal above, the dongle reported `accepted: true` and `xboxConfigured: false`; every return reached `xboxConfigured: true`. Game observations came from the console's HDMI output. The run ended on the XBMC dashboard with all four pads attached and released.

### Boss exit regression test

In a staged test copy, save the following as `data/tours/00 Mode Check.txt`. Select Tour, choose 00 Mode Check, and play with one human and one bot.

```text
1.8.0.0
0smw,21,5,1,0,Shyguy Tag,1,0,0
0smw,17,1,1,0,Greed,310,1,2,0
0smw,1001,5,1,0,Hammer Boss,0,0,3
```

Finish Shyguy Tag and Greed. In the Hammer Boss fight, let both players run out of lives, then press Start on the loss screen. The scoreboard should retain the first two results. Select Next and start the boss fight again. Repeat the loss and retry at least three times in the same session. The v0.4.1 hardware failure showed an out-of-memory error loading `Land_Classic.png` on the way back to the scoreboard. Remove the test tour before packaging.

To stress music loading, use a disposable copy of the Standard game music pack. Keep its four menu and results entries and set each gameplay category in `Music.txt` to the single track `SMB_Overground.ogg`. Repeat the tour, then enter the SMB3 world in the same session. Finish Grassland 1, return to the overworld and start the next level. Check that the song plays during matches and that menu and results music still switch. Package the original playlist.

### Four-player tileset memory regression

Use the Classic asset packs, set all four slots to human, and ready each controller separately. Start a 10-second Time Limit match on Lake Blues. Xbox v0.4.3 ran out of memory loading `powerdown.wav` on a physical 128 MiB Xbox. The same release ran out of memory loading a platform image in 64 MiB xemu with one player and three bots. Both failures happened before the first match became playable.

For repeated map changes, play Lake Blues, Clean Air, The Mausoleum and Moby Dick twice without restarting the game. Check that each match loads, accepts input and returns to the scoreboard. On the physical Xbox, four controller ports played seven Coin Collection matches with a one-coin goal and 12 coins on the map, followed by a two-minute Time Limit match on Moby Dick. All eight returned to the scoreboard. The final match was a four-way tie, so the tour left its eighth medal column empty for a replay.

The Xbox build now decodes stock full-size tileset PNGs one row at a time and keeps the tiles the map uses. Previews load the size they need. In a 64 MiB xemu run through all 290 map previews twice, the lowest available memory sampled after a preview rose from 1.88 MiB to 11.61 MiB. The gameplay build finished the eight-stage tour in the same memory configuration.

## Upstream review build

The [review branch](https://github.com/ZacharyLeahan/supermariowar-xbox/tree/xbox/current-port) builds from upstream's SDL3 source. Its [CI artifact for commit `4f330603`](https://github.com/ZacharyLeahan/supermariowar-xbox/actions/runs/48609739628) was tested on an original Xbox on December 10, 2026. The executable read back from the console matched the CI SHA-256, `fffb43f8e9958e8f03f34445be9d7d41508b4aa4d56b223886ce43846fa20f54`.

The controller navigated into a Classic match on Osmu. Stereo audio was captured during play. LT + RT + Back + Black returned the console to its default XBMC dashboard, where navigation produced sound on both channels.

## NXDK compatibility build

The previous Xbox port and its source history are preserved here. Its lock uses XboxDev/nxdk commit `848bc0e9b4cfbc07905b95acd63d7a08f82f89dc`. This build reconstructs the older SDL2 game revision that the original port targets. Its native Windows and macOS double-click launchers are in this directory. See the [compatibility build and controls](README.md).

## Following upstream

Check both SDKs when preparing a release. Compare the version in [build-current.sh](build-current.sh) with the [latest XODK release](https://github.com/kooscode/xodk/releases/latest), and the NXDK revision in [upstream-lock.json](upstream-lock.json) with [NXDK master](https://github.com/XboxDev/nxdk/commits/master/). For XODK, update the release, source commit and archive checksum together. For NXDK, check the pinned SDL submodule and recheck each carried patch against the new tree. Build the affected target from a clean checkout and repeat the relevant host tests, an xemu match, and a physical Xbox match and dashboard return before publishing the new pin. Update the corresponding tracker with the tested revision and any remaining gap. [XODK tracker](XODK-UPSTREAM-CANDIDATES.md) · [NXDK tracker](NXDK-UPSTREAM-CANDIDATES.md)

From a clone of this fork, configure the upstream remote once with `git remote add upstream https://github.com/mmatyas/supermariowar.git` if it is missing. Fetch both branches before checking their history.

```sh
git fetch upstream master
git fetch origin main
git rev-list --left-right --count upstream/master...origin/main
```

The first number counts upstream commits missing from the fork. Zero means the fork contains upstream's current tip. The second number counts commits unique to the fork. When the first number is positive, create a sync branch from `origin/main` and merge `upstream/master`. Review any changes to the `data` submodule pointer, run `git submodule update --init -- data`, and check that the Xbox staging command above accepts the updated assets. Merge the reviewed sync branch into `main`.

To prepare an Xbox contribution, branch from `upstream/master`. Use `git diff upstream/master...origin/main -- src` to inventory shared changes. Bring over the current target and only the hooks it needs, including controller input, graphics format and settings storage. Test the build from that branch so a reviewer can reproduce it without the fork's compatibility port or release workflow.

[XODK v0.1.13](https://github.com/kooscode/xodk/releases/tag/v0.1.13) · [XODK component credits](https://github.com/kooscode/xodk/blob/v0.1.13/THIRD_PARTY.md) · [NXDK revision](https://github.com/XboxDev/nxdk/commit/848bc0e9b4cfbc07905b95acd63d7a08f82f89dc)
