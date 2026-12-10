#pragma once

#include "gfx.h"
#include "TileTypes.h"

#include <array>
#include <filesystem>
#include <vector>


enum class DrawSize {
    Ingame,
    Preview,
    Thumbnail,
};


class CTileset {
public:
    // The map format supports tilesets with up to 128x128 tiles
    static constexpr int MAX_TILES_PER_AXIS = 128;
    static constexpr int MAX_TILES = MAX_TILES_PER_AXIS * MAX_TILES_PER_AXIS;

    explicit CTileset(std::filesystem::path dir);
    void ensureLoaded();
    void releaseSprites();
    bool isLoaded() const { return m_hasTileInfo; }
    bool isModified() const { return m_modified; }

    void saveTileset() const;

    TileType tileType(size_t iTileCol, size_t iTileRow) const;
    void setTileType(size_t iTileCol, size_t iTileRow, TileType type);
    TileType incrementTileType(size_t iTileCol, size_t iTileRow);
    TileType decrementTileType(size_t iTileCol, size_t iTileRow);

    void draw(DrawSize drawsize, const SDL_Rect& srcRect, SDL_Surface* dstSurface, const SDL_Rect& dstRect);

    const std::string& name() const { return m_name; }
    short height() const { return m_height; }
    short width() const { return m_width; }

    const gfxSprite& sprite(DrawSize size);
#ifdef XODK
    void packGameTiles(std::vector<short> indices);
#endif

private:
    std::string m_name;
    std::filesystem::path m_tileset_dir;
    std::vector<TileType> m_tiletypes;

    gfxSprite m_sprite_large;
    gfxSprite m_sprite_medium;
    gfxSprite m_sprite_small;
#ifdef XODK
    gfxSprite m_gameAtlas;
    std::vector<short> m_gameTiles;
#endif

    short m_width = 0;
    short m_height = 0;
    bool m_modified = false;
    bool m_hasTileInfo = false;
};


class CTilesetManager {
public:
    explicit CTilesetManager(const std::filesystem::path& gfxPack);

    size_t indexFromName(const std::string& name) const;
    CTileset* tileset(size_t index);
    void releaseSpritesForMapChange(const std::string& nextMap, bool preview);
    size_t count() const { return m_tilesets.size(); }

    void Draw(SDL_Surface* dstSurface, size_t iTilesetID, DrawSize iTileSize,
        short iSrcTileCol, short iSrcTileRow,
        short iDstTileCol, short iDstTileRow);
    void saveTilesets() const;

    size_t classicTilesetIndex() const {
        return m_classicTilesetIndex;
    }
    CTileset* classicTileset() {
        return tileset(classicTilesetIndex());
    }

    static const SDL_Rect& rect(DrawSize size, size_t col, size_t row);
    static const SDL_Rect& rect(DrawSize size, size_t idx);

private:
    std::vector<CTileset> m_tilesets;
    std::string m_cachedMap;
    bool m_cachedPreview = false;
    size_t m_classicTilesetIndex = SIZE_MAX;

    static const std::array<SDL_Rect, CTileset::MAX_TILES> s_rects_ingame;
    static const std::array<SDL_Rect, CTileset::MAX_TILES> s_rects_preview;
    static const std::array<SDL_Rect, CTileset::MAX_TILES> s_rects_thumb;
};
