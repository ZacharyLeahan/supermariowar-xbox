# Upstream game patch candidates

## Reduce peak memory during matches and map transitions

**Candidate for Super Mario War.** The game streams background music from disk, sizes the animation buffer to the map, releases old graphics before loading replacements, and loads the map preview when the settings menu needs it. These changes shipped together in the Xbox fork. [Patch](https://github.com/ZacharyLeahan/supermariowar-xbox/commit/46aaff05)

**Windows benefit.** On Windows 11 Pro, peak private memory through the third Hammer Boss loss and scoreboard return fell from 145.2 MiB at `1c421f1a` to 135.6 MiB at `46aaff05`. The 9.6 MiB saving is for the combined patch in one matched comparison. Both builds completed Shyguy Tag, Greed, all three boss exits, and SMB3 Grassland 1 and 2 with `SMB_Overground.ogg` selected for gameplay. Neither crash reproduced on Windows.

**Original Xbox impact.** The console had run out of memory loading a map background after a boss loss and loading music between stages. The patched build passed both sequences on hardware. [Reproduction steps](BUILD.md#boss-exit-regression-test)
