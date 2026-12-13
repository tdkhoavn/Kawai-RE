#pragma once

#include <cstdint>

namespace kawai {

// Visual Basic 5's Rnd. See docs/re/vb-random.md and docs/adr/0001.
class VbRandom {
public:
    static constexpr std::uint32_t kInitialState = 0x50000;

    explicit VbRandom(std::uint32_t state = kInitialState) : state_(state & 0xFFFFFF) {}

    // Randomize <number>
    void randomize(double number);

    // Int(Rnd * n), for 0 <= n <= 256
    int below(int n);

    std::uint32_t state() const { return state_; }

private:
    std::uint32_t state_;
};

}  // namespace kawai
