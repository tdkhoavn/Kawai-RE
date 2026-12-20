#pragma once

#include <string>

#include "core/record.h"
#include "core/rules.h"

namespace kawai {

// Load the Record kept in `folder`. Results on Boards of different sizes cannot
// be compared, so each size has its own file. The first time, take over the one
// of the Original if this computer has it and the Board is the same; the file of
// the Original is only read.
// Throws std::runtime_error if our own file is damaged, so that the game
// never overwrites results it cannot read.
Record loadRecord(const std::string& folder, BoardSize size);

// Returns false, and logs why, if the file cannot be written.
bool saveRecord(const std::string& folder, BoardSize size, const Record& record);

}  // namespace kawai
