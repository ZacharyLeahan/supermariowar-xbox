#include "TilesetManager.h"

#include <algorithm>
#include <format>

void CTileset::packGameTiles(std::vector<short> indices)
{
    std::sort(indices.begin(), indices.end());
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
    const int count = static_cast<int>(indices.size());
    const int columns = std::min(16, count);
    const int rows = (count + columns - 1) / columns;
    auto atlas = gfxSprite::blank(columns * TILESIZE, rows * TILESIZE);
    const gfxSprite& sheet = sprite(DrawSize::Ingame);
    SDL_Surface* dst = atlas.getSurface();
    const auto key = SDL_MapSurfaceRGB(dst, 255, 0, 255);
    if (!SDL_FillSurfaceRect(dst, nullptr, key) || !SDL_SetSurfaceColorKey(dst, true, key))
        throw std::format("Couldn't initialize tiles for {}: {}", name(), SDL_GetError());
    for (int i = 0; i < count; ++i) {
        const int tile = indices[i];
        SDL_Rect srcRect{tile % MAX_TILES_PER_AXIS * TILESIZE, tile / MAX_TILES_PER_AXIS * TILESIZE, TILESIZE, TILESIZE};
        SDL_Rect dstRect{i % columns * TILESIZE, i / columns * TILESIZE, TILESIZE, TILESIZE};
        if (!SDL_BlitSurface(sheet.getSurface(), &srcRect, dst, &dstRect))
            throw std::format("Couldn't copy tiles for {}: {}", name(), SDL_GetError());
    }
    m_gameAtlas = std::move(atlas);
    m_gameTiles = std::move(indices);
    m_sprite_large = gfxSprite();
}
