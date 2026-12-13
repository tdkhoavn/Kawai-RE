#pragma once

#include <string>

#include "core/record.h"

namespace kawai {

// Load the Record kept in `folder`. The first time, take over the one of the
// Original if this computer has it; the file of the Original is only read.
// Throws std::runtime_error if our own file is damaged, so that the game
// never overwrites results it cannot read.
Record loadRecord(const std::string& folder);

// Returns false, and logs why, if the file cannot be written.
bool saveRecord(const std::string& folder, const Record& record);

}  // namespace kawai
