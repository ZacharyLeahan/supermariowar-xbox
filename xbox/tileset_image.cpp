#include "tileset_image.h"
#include "TilesetManager.h"

#include <png.h>
#include <cstdio>
#include <memory>
#include <vector>

namespace {
struct PngReader {
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png ? png_create_info_struct(png) : nullptr;
    ~PngReader() { png_destroy_read_struct(&png, &info, nullptr); }

    bool open(FILE* file)
    {
        if (!info)
            return false;
        if (setjmp(png_jmpbuf(png)))
            return false;
        png_init_io(png, file);
        png_read_info(png, info);
        return png_get_color_type(png, info) == PNG_COLOR_TYPE_RGB &&
            png_get_bit_depth(png, info) == 8 &&
            png_get_interlace_type(png, info) == PNG_INTERLACE_NONE &&
            !png_get_valid(png, info, PNG_INFO_tRNS);
    }

    bool readRows(SDL_Surface* surface, unsigned char* row)
    {
        if (setjmp(png_jmpbuf(png)))
            return false;
        auto* dst = static_cast<unsigned char*>(surface->pixels);
        for (int y = 0; y < surface->h; ++y) {
            png_read_row(png, row, nullptr);
            if (!SDL_ConvertPixels(surface->w, 1, SDL_PIXELFORMAT_RGB24, row, surface->w * 3,
                                   surface->format, dst, surface->pitch))
                return false;
            dst += surface->pitch;
        }
        png_read_end(png, nullptr);
        return true;
    }
};

gfxSprite readRgbSheet(const std::filesystem::path& path)
{
    std::unique_ptr<FILE, decltype(&std::fclose)> file(std::fopen(path.generic_string().c_str(), "rb"), &std::fclose);
    PngReader reader;
    if (!file || !reader.open(file.get()))
        return gfxSprite();
    const auto w = png_get_image_width(reader.png, reader.info);
    const auto h = png_get_image_height(reader.png, reader.info);
    if (w > CTileset::MAX_TILES_PER_AXIS * TILESIZE || h > CTileset::MAX_TILES_PER_AXIS * TILESIZE)
        return gfxSprite();
    auto sheet = gfxSprite::blank(w, h);
    std::vector<unsigned char> row(w * 3);
    auto* surface = sheet.getSurface();
    if (!reader.readRows(surface, row.data()) ||
        !SDL_SetSurfaceColorKey(surface, true, SDL_MapSurfaceRGB(surface, 255, 0, 255)))
        return gfxSprite();
    return sheet;
}
}

gfxSprite xbox::loadTilesetImage(const std::filesystem::path& path)
{
    // Stock sheets are RGB PNGs. Decode one row at a time into the display format.
    auto sheet = readRgbSheet(path);
    if (sheet)
        return sheet;
    return ImageLoader(path).create();
}
