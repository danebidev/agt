#pragma once

#include <agt/ui/draw.hpp>
#include <string>

template<class... Ts>
struct overloads : Ts... { using Ts::operator()...; };

namespace agt::backend { class Renderer; }

namespace agt::ui {

struct Data {
    draw::DrawCtx& draw_ctx;
    struct FontManager& fonts;
    backend::Renderer& renderer;
};

struct ElementSlice {
    size_t offset;
    size_t length;
};

/*
Given a string and current index, get the codepoint at index
and advance the index to the last byte of the codepoint.
*/
uint32_t get_codepoint(const std::string& data, size_t& idx);

} // namespace agt::ui
