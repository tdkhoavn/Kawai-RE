#pragma once

namespace kawai {

// The cells that can hold Tiles, without the empty border.
struct BoardSize {
    int columns, rows;
    constexpr int tileCount() const { return columns * rows; }
    friend constexpr bool operator==(BoardSize a, BoardSize b) { return a.columns == b.columns && a.rows == b.rows; }
    friend constexpr bool operator!=(BoardSize a, BoardSize b) { return !(a == b); }
};

// Everything about the rules that depends on the device.
struct Rules {
    BoardSize board;
    int classicSeconds;  // for each Stage
    int lives;           // at the start of a game
};
inline constexpr Rules kOriginalRules{{16, 9}, 600, 10};
// For a phone, see docs/adr/0007
inline constexpr Rules kPhoneRules{{12, 7}, 360, 3};

}  // namespace kawai
