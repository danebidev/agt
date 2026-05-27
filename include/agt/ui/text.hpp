#pragma once

#include <agt/ui/utils.hpp>
#include <agt/utils.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <map>
#include <filesystem>
#include <vector>

namespace agt::ui {

struct Character {
    std::vector<uint8_t> pixels;

    Size sz;
    glm::ivec2 bearing;
    // in 1/64th pixels
    long advance;

    Character(FT_Face face, uint32_t codepoint);
};

struct FontMetrics {
    int ascent;
    int descent;
    int line_height;
};

struct GlyphKey {
    uint32_t font_id;
    uint32_t size;
    uint32_t codepoint;

    bool operator<(const GlyphKey& other) const {
        if (font_id != other.font_id)
            return font_id < other.font_id;
        if (size != other.size)
            return size < other.size;
        return codepoint < other.codepoint;
    }
};

struct FontInstanceKey {
    uint32_t font_id;
    uint32_t size;

    bool operator<(const FontInstanceKey& other) const {
        if (font_id != other.font_id)
            return font_id < other.font_id;
        return size < other.size;
    }
};

class FontManager {
private:
    FT_Library ft;
    std::map<uint32_t, FT_Face> faces;
    std::map<GlyphKey, Character> glyph_cache;
    std::map<FontInstanceKey, FontMetrics> metrics_cache;
    uint32_t next_font_id = 0;

    void set_size(FT_Face face, uint32_t size);

public:
    FontManager();
    ~FontManager();

    uint32_t load_font(const std::filesystem::path& path);
    uint32_t load_default_font();

    const FontMetrics& get_metrics(uint32_t font_id, uint32_t size);
    Character& get_glyph(uint32_t font_id, uint32_t size, uint32_t codepoint);
    draw::TextureHandle get_glyph_texture(backend::Renderer& renderer, uint32_t font_id, uint32_t size, uint32_t codepoint);
};

}
