#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "core/rules.h"
#include "core/vb_random.h"

namespace kawai {

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }
    friend bool operator!=(Point a, Point b) { return !(a == b); }
};

struct Tile {
    int sprite = 0;
    int kind = 0;  // Tiles match by kind, not by sprite
};

// How many pictures there are, and the kind that each one belongs to.
constexpr int kSpriteCount = 42, kKindCount = 36;
constexpr int kindOf(int sprite) { return sprite < 34 ? sprite : 34 + (sprite - 34) / 4; }

// Corner points of a Link, 2 to 4 of them, starting and ending on a Tile.
using Link = std::vector<Point>;

// The grid of cells, including the empty border a Link may pass through.
// Rules: docs/spec/gameplay.md
class Board {
public:
    static constexpr int kStageCount = 7;

    // `size` has an even number of columns, and room for whole kinds of 4 Tiles.
    explicit Board(BoardSize size = kOriginalRules.board)
        : size_(size), cells_(static_cast<std::size_t>(columns() * rows())) {}

    BoardSize size() const { return size_; }
    // Including the border.
    int columns() const { return size_.columns + 2; }
    int rows() const { return size_.rows + 2; }

    const std::optional<Tile>& at(Point p) const { return cells_[index(p)]; }
    void set(Point p, std::optional<Tile> tile) { cells_[index(p)] = tile; }
    bool contains(Point p) const {
        return p.x >= 0 && p.x < columns() && p.y >= 0 && p.y < rows();
    }

    // Lay out all Tiles in order, unshuffled. A Board too small for every kind
    // gets a random choice of them; otherwise `random` is not used.
    void deal(VbRandom& random);
    // Permute the remaining Tiles among the cells they occupy.
    void shuffle(VbRandom& random);
    // Move Tiles the way `stage` (0-based) does after a Pair is removed.
    void shift(int stage);

    // The Link the Original would pick, ignoring whether the kinds match.
    std::optional<Link> findLink(Point a, Point b) const;
    // The first matching pair that has a Link.
    std::optional<std::pair<Point, Point>> findMove() const;

private:
    std::size_t index(Point p) const { return static_cast<std::size_t>(p.y * columns() + p.x); }
    bool isClear(const Link& link) const;
    void compact(Point first, Point step, int length);

    BoardSize size_;
    std::vector<std::optional<Tile>> cells_;
};

}  // namespace kawai
