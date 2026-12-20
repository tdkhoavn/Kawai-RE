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
The table of best Classic results with player names, kept between sessions.
_Avoid_: high score, ranking, bảng thành tích

**Mode**:
The time rule of a game, chosen by the player before it starts.
_Avoid_: difficulty, game type, chế độ

**Classic**:
The Mode with fixed rules, and the only one whose results enter the Record. On Windows these are the Original's rules; on iOS the Board is smaller, the time shorter and the reshuffles fewer.
_Avoid_: normal, default mode, original mode

**Custom Time**:
The Mode in which the player sets the time limit of each Stage.
_Avoid_: timed mode, custom mode

**Untimed**:
The Mode without a time limit; the game can still be lost by running out of moves.
_Avoid_: immortal, endless, bất tử

**Saved Game**:
The one unfinished game kept so that the player can continue it later.
_Avoid_: save file, checkpoint, ván lưu

## Reverse engineering

**Original**:
The unmodified D4s.exe v1.02 supplied by the user; the reference for correct behaviour.
_Avoid_: binary, game exe

**Rewrite**:
The C++17/SDL2 reimplementation that reproduces the Original's behaviour in Classic on Windows, and adds other Modes and a version for iOS.
_Avoid_: port, clone, remake

**Quirk**:
A flaw in the Original's behaviour that the Rewrite reproduces by default.
_Avoid_: bug, lỗi gốc
