# Kawai-RE

Reverse engineering of D4s.exe (KAWAI連連看2 v1.02, a Taiwanese VB5 tile-matching game) and its behaviour-faithful rewrite.

## Game

**Tile**:
One picture placed in a cell of the Board; removed together with an identical Tile.
_Avoid_: piece, card, quân, hình

**Board**:
The grid of cells holding Tiles, including the empty border that a Link may pass through.
_Avoid_: grid, field, bàn cờ

**Link**:
A valid connection between two identical Tiles through empty cells.
_Avoid_: path, connection, đường nối

**Pair**:
Two identical Tiles removed by one Link.
_Avoid_: match, cặp

**Stage**:
One playable level of a game, possibly with its own tile-shifting behaviour.
_Avoid_: level, round, màn, ván

**Record**:
The table of best results with player names, kept between sessions.
_Avoid_: high score, ranking, bảng thành tích

## Reverse engineering

**Original**:
The unmodified D4s.exe v1.02 supplied by the user; the reference for correct behaviour.
_Avoid_: binary, game exe

**Rewrite**:
The C++17/SDL2 reimplementation that reproduces the Original's behaviour.
_Avoid_: port, clone, remake

**Quirk**:
A flaw in the Original's behaviour that the Rewrite reproduces by default.
_Avoid_: bug, lỗi gốc
