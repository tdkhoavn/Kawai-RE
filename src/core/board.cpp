#include "core/board.h"

#include <algorithm>
#include <array>
#include <numeric>

namespace kawai {

namespace {

// The first cell that can hold a Tile; the last one depends on the size.
constexpr int kLeft = 1, kTop = 1;

int sign(int v) { return (v > 0) - (v < 0); }

}  // namespace

void Board::deal(VbRandom& random) {
    std::array<int, kKindCount> kinds;
    std::iota(kinds.begin(), kinds.end(), 0);
    const int used = size_.tileCount() / 4;
    if (used < kKindCount)
        for (int i = 0; i < used; ++i) std::swap(kinds[i], kinds[i + random.below(kKindCount - i)]);

    std::fill(cells_.begin(), cells_.end(), std::nullopt);
    int i = 0;
    for (int y = kTop; y <= size_.rows; ++y)
        for (int x = kLeft; x <= size_.columns; ++x, ++i) {
            // The last two kinds have a different sprite for each of their Tiles.
            const int kind = kinds[i / 4];
            set({x, y}, Tile{kind < 34 ? kind : 34 + (kind - 34) * 4 + i % 4, kind});
        }
}

void Board::shuffle(VbRandom& random) {
    std::vector<std::optional<Tile>*> tiles;
    for (auto& cell : cells_)
        if (cell) tiles.push_back(&cell);
    const int last = static_cast<int>(tiles.size()) - 1;
    for (int pass = 0; pass < 80; ++pass)
        for (int i = 0; i <= last; ++i)
            std::swap(*tiles[random.below(last)], *tiles[i]);
}

// Pack the Tiles of a line of cells towards `first`, keeping their order.
void Board::compact(Point first, Point step, int length) {
    Point target = first;
    for (Point p = first; length > 0; --length, p = {p.x + step.x, p.y + step.y}) {
        if (!at(p)) continue;
        if (p != target) std::swap(cells_[index(target)], cells_[index(p)]);
        target = {target.x + step.x, target.y + step.y};
    }
}

void Board::shift(int stage) {
    const auto [width, height] = size_;
    const int right = width, bottom = height, half = width / 2;
    const int middle = kLeft + half;  // first column of the right half
    if (stage == 1 || stage == 2) {
        for (int x = kLeft; x <= right; ++x) {
            if (stage == 1) compact({x, kTop}, {0, 1}, height);
            else compact({x, bottom}, {0, -1}, height);
        }
        return;
    }
    for (int y = kTop; y <= bottom; ++y) {
        switch (stage) {
            case 3: compact({kLeft, y}, {1, 0}, width); break;
            case 4: compact({right, y}, {-1, 0}, width); break;
            case 5:
                compact({kLeft, y}, {1, 0}, half);
                compact({right, y}, {-1, 0}, half);
                break;
            case 6:
                compact({middle - 1, y}, {-1, 0}, half);
                compact({middle, y}, {1, 0}, half);
                break;
            default: break;
        }
    }
}

// Whether every cell on the Link, except its two ends, is empty.
bool Board::isClear(const Link& link) const {
    const Point a = link.front(), b = link.back();
    for (std::size_t i = 1; i < link.size(); ++i) {
        const Point to = link[i];
        const Point step{sign(to.x - link[i - 1].x), sign(to.y - link[i - 1].y)};
        for (Point p = link[i - 1];; p = {p.x + step.x, p.y + step.y}) {
            if (p != a && p != b && at(p)) return false;
            if (p == to) break;
        }
    }
    return true;
}

std::optional<Link> Board::findLink(Point a, Point b) const {
    if (a == b) return std::nullopt;
    if (a.x > b.x || (a.x == b.x && a.y > b.y)) std::swap(a, b);

    std::optional<Link> found;
    const auto attempt = [&](Link link) {
        if (isClear(link)) found = std::move(link);
        return found.has_value();
    };
    const auto viaColumn = [&](int c) { return attempt({a, {c, a.y}, {c, b.y}, b}); };
    const auto viaRow = [&](int r) { return attempt({a, {a.x, r}, {b.x, r}, b}); };
    const int top = std::min(a.y, b.y), bottom = std::max(a.y, b.y);

    const auto columnsOutside = [&] {
        for (int c = a.x - 1; c >= 0; --c)
            if (viaColumn(c)) return true;
        for (int c = b.x + 1; c < columns(); ++c)
            if (viaColumn(c)) return true;
        return false;
    };
    const auto rowsOutside = [&] {
        for (int r = top - 1; r >= 0; --r)
            if (viaRow(r)) return true;
        for (int r = bottom + 1; r < rows(); ++r)
            if (viaRow(r)) return true;
        return false;
    };

    // The order of attempts decides which Link is shown; see the spec.
    if (a.x == b.x) {
        attempt({a, b}) || columnsOutside();
        return found;
    }
    if (a.y == b.y) {
        attempt({a, b}) || rowsOutside();
        return found;
    }
    if (attempt({a, {b.x, a.y}, b}) || attempt({a, {a.x, b.y}, b})) return found;
    for (int c = a.x + 1; c < b.x; ++c)
        if (viaColumn(c)) return found;
    for (int r = top + 1; r < bottom; ++r)
        if (viaRow(r)) return found;
    rowsOutside() || columnsOutside();
    return found;
}

std::optional<std::pair<Point, Point>> Board::findMove() const {
    const int width = columns(), count = width * rows();
    for (int i = 0; i < count; ++i) {
        if (!cells_[i]) continue;
        for (int j = i + 1; j < count; ++j) {
            if (!cells_[j] || cells_[i]->kind != cells_[j]->kind) continue;
            const Point a{i % width, i / width}, b{j % width, j / width};
            if (findLink(a, b)) return std::pair{a, b};
        }
    }
    return std::nullopt;
}

}  // namespace kawai
