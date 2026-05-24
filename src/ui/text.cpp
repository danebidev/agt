#include <agt/ui/text.hpp>

#include <glm/vec2.hpp>
#include <glbinding/gl43/gl.h>
#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>
#include <fontconfig/fontconfig.h>

using namespace ::gl;
using namespace dwhbll::debug;
using namespace dwhbll::console;

namespace agt::ui {

Character::Character(FT_Face face, uint32_t codepoint) {
    FT_Error error = FT_Load_Char(face, codepoint, FT_LOAD_RENDER);
    if(error)
        panic("Failed to load character '{}' while loading font: {:X}",
                             static_cast<char>(codepoint), error);

    sz = { face->glyph->bitmap.width, face->glyph->bitmap.rows };
    bearing = { static_cast<int32_t>(face->glyph->bitmap_left),
                static_cast<int32_t>(face->glyph->bitmap_top) };
    advance = face->glyph->advance.x;

    size_t buf_size = sz.width * sz.height;
    if(buf_size)
        pixels.assign(face->glyph->bitmap.buffer, face->glyph->bitmap.buffer + buf_size);
}

FontManager::FontManager() {
    FT_Error error = FT_Init_FreeType(&ft);
    if(error)
        panic("Failed loading freetype: {:X}", error);
    load_default_font();
}

FontManager::~FontManager() {
    for (auto& [id, face] : faces) {
        FT_Done_Face(face);
    }
    FT_Done_FreeType(ft);
}

uint32_t FontManager::load_font(const std::filesystem::path& path) {
    FT_Face face;
    if(FT_New_Face(ft, path.c_str(), 0, &face))
        panic("Failed loading font: {}", path.string());

    uint32_t id = next_font_id++;
    faces[id] = face;
    return id;
}

uint32_t FontManager::load_default_font() {
    if (!FcInit())
        panic("Fontconfig init failed\n");

    FcPattern *pattern = FcNameParse((FcChar8 *)"monospace");
    FcConfigSubstitute(NULL, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);

    FcResult result;
    FcPattern *font = FcFontMatch(NULL, pattern, &result);

    std::string font_path;
    if (font) {
        FcChar8 *file = NULL;
        if (FcPatternGetString(font, FC_FILE, 0, &file) == FcResultMatch)
            font_path = reinterpret_cast<const char*>(file);
        FcPatternDestroy(font);
    }
    FcFini();

    if (font_path.empty())
        panic("Default font not found");

    return load_font(font_path);
}

void FontManager::set_size(FT_Face face, uint32_t size) {
    FT_Set_Pixel_Sizes(face, 0, size);
}

const FontMetrics& FontManager::get_metrics(uint32_t font_id, uint32_t size) {
    FontInstanceKey key = { font_id, size };
    auto it = metrics_cache.find(key);
    if (it != metrics_cache.end())
        return it->second;

    auto face_it = faces.find(font_id);
    if (face_it == faces.end())
        panic("Font ID {} not found", font_id);

    FT_Face face = face_it->second;
    set_size(face, size);

    FontMetrics metrics;
    metrics.ascent = face->size->metrics.ascender >> 6;
    metrics.descent = face->size->metrics.descender >> 6;
    metrics.line_height = face->size->metrics.height >> 6;

    return metrics_cache.emplace(key, metrics).first->second;
}

Character& FontManager::get_glyph(uint32_t font_id, uint32_t size, uint32_t codepoint) {
    GlyphKey key = { font_id, size, codepoint };
    auto it = glyph_cache.find(key);
    if (it != glyph_cache.end())
        return it->second;

    auto face_it = faces.find(font_id);
    if (face_it == faces.end())
        panic("Font ID {} not found", font_id);

    FT_Face face = face_it->second;
    set_size(face, size);

    return glyph_cache.emplace(key, Character(face, codepoint)).first->second;
}

int32_t FontManager::get_glyph_texture(draw::DrawCtx& ctx, uint32_t font_id, uint32_t size, uint32_t codepoint) {
    Character& ch = get_glyph(font_id, size, codepoint);

    for (int i = 0; i < ctx.textures.size(); ++i) {
        if (ctx.textures[i].src_buf == ch.pixels.data() && 
            ctx.textures[i].sz.width == ch.sz.width &&
            ctx.textures[i].sz.height == ch.sz.height) {
            return i;
        }
    }

    draw::Texture t;
    t.id = 0;
    t.sz = ch.sz;
    t.src_buf = ch.pixels.data();
    t.status = draw::Texture::Status::CREATE;

    size_t pixel_count = t.sz.width * t.sz.height;
    t.buf.resize(pixel_count * 4);
    for (size_t i = 0; i < pixel_count; ++i) {
        uint8_t a = ch.pixels[i];
        size_t out = i * 4;
        t.buf[out + 0] = 255;
        t.buf[out + 1] = 255;
        t.buf[out + 2] = 255;
        t.buf[out + 3] = a;
    }

    ctx.textures.push_back(std::move(t));
    return ctx.textures.size() - 1;
}

}
