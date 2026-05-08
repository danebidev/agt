#include <string>
#include <cstdint>
#include <agt/ui/utils.hpp>

#define ONE_BYTE_MASK   0b10000000
#define ONE_BYTE_RES    0b00000000
#define TWO_BYTE_MASK   0b11100000
#define TWO_BYTE_RES    0b11000000
#define THREE_BYTE_MASK 0b11110000
#define THREE_BYTE_RES  0b11100000
#define FOUR_BYTE_MASK  0b11111000
#define FOUR_BYTE_RES   0b11110000
#define EXTRA_MASK      0b00111111

namespace agt::ui {
 
uint32_t get_codepoint(const std::string& data, size_t& idx) {
    uint32_t codepoint = 0;
    auto byte_count = 0;
    char temp = data[idx];

    if ((temp & ONE_BYTE_MASK) == ONE_BYTE_RES) {
        codepoint = temp;
    }
    else if ((temp & TWO_BYTE_MASK) == TWO_BYTE_RES) {
        codepoint = temp & ~TWO_BYTE_MASK;
        byte_count = 1;
    }
    else if ((temp & THREE_BYTE_MASK) == THREE_BYTE_RES) {
        codepoint = temp & ~THREE_BYTE_MASK;
        byte_count = 2;
    }
    else if ((temp & FOUR_BYTE_MASK) == FOUR_BYTE_RES) {
        codepoint = temp & ~FOUR_BYTE_MASK;
        byte_count = 3;
    }

    for (int i = 0; i < byte_count; ++i) {
        temp = data[++idx];
        codepoint = (codepoint << 6) | (temp & EXTRA_MASK);
    }

    return codepoint;
}

} // namespace agt::ui
