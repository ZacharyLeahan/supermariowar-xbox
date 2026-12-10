# Upstream game patch candidates

## Reduce peak memory during matches and map transitions

**Candidate for Super Mario War.** The game streams background music from disk, sizes the animation buffer to the map, releases old graphics before loading replacements, and loads the map preview when the settings menu needs it. These changes shipped together in the Xbox fork. [Patch](https://github.com/ZacharyLeahan/supermariowar-xbox/commit/46aaff05)

**Windows benefit.** On Windows 11 Pro, peak private memory through the third Hammer Boss loss and scoreboard return fell from 145.2 MiB at `1c421f1a` to 135.6 MiB at `46aaff05`. The 9.6 MiB saving is for the combined patch in one matched comparison. Both builds completed Shyguy Tag, Greed, all three boss exits, and SMB3 Grassland 1 and 2 with `SMB_Overground.ogg` selected for gameplay. Neither crash reproduced on Windows.

**Original Xbox impact.** The console had run out of memory loading a map background after a boss loss and loading music between stages. The patched build passed both sequences on hardware. [Reproduction steps](BUILD.md#boss-exit-regression-test)

## Release cached tileset images between maps

**Candidate for Super Mario War.** As a session visits maps with different tilesets, the game keeps their decoded images in memory. Xbox v0.4.3 frees the large, medium and small images for unmodified tilesets when a different map opens. The preview and match can still reuse the images for the same map. [Patch](https://github.com/ZacharyLeahan/supermariowar-xbox/commit/d0a357a4)

**Original Xbox evidence.** In v0.4.2, a 128 MiB Xbox ran out of memory loading the SMB3 tileset after the fourth round (Greed on Fortress). With the patch, the same console finished all eight rounds with one controller and three bots. The patched build also finished the tour in 64 MiB xemu with one bot.

**Windows evaluation pending.** The map-change call currently runs only on Xbox. Windows could use less memory across a long tour, but consecutive maps that share a tileset could take longer to load because the game decodes those images again. The 9.6 MiB measurement above applies only to the earlier patch.

**Proposed Windows test.** Compare two Windows builds of `d0a357a4`, enabling the map-change call in one. Start each run in a fresh process with the same assets and player settings. Play Valley, Wonder Winterland, Field Day, Fortress, Watery Day, DoomsDay, Flying Fortress and Rat Race in order, then repeat the tour in the same session. Record peak private bytes, private bytes at each scoreboard and time from match start to playable. Include a same-map rematch to check cache reuse.

## Load tileset image sizes on demand

The game can keep tile dimensions and collision types separately from the decoded images. A Windows upstream patch could load the preview and thumbnail sizes on first use, preserving the downscaling fallback for custom tilesets. Measure Windows peak private bytes and preview latency on Lake Blues and when switching between the selector and a match. Windows memory savings for this change remain unmeasured. The Xbox measurements also include row-by-row PNG decoding and packing the tiles used by each map. [Xbox regression test](BUILD.md#four-player-tileset-memory-regression)
