#include "core/vb_random.h"

#include <cstring>

namespace kawai {

void VbRandom::randomize(double number) {
    std::uint64_t bits;
    static_assert(sizeof bits == sizeof number);
    std::memcpy(&bits, &number, sizeof bits);
    const auto high = static_cast<std::uint32_t>(bits >> 32);
    const std::uint32_t mixed = (high << 8) ^ (high >> 8);
    state_ = (state_ & 0xFF) | (mixed & 0xFFFF00);
}

int VbRandom::below(int n) {
    state_ = (state_ * 0xFD43FD + 0xC39EC3) & 0xFFFFFF;
    return static_cast<int>((static_cast<std::uint64_t>(state_) * n) >> 24);
}

}  // namespace kawai
