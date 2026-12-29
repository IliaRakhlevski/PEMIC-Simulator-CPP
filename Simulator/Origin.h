#pragma once
#include "../Computer Logic Elements/ControlUnit.h"
#include "../Computer Logic Elements/Word.h"
#include <cstdint>
#include <string>
#include <vector>


// Who has given an element its last value
enum class OriginKind
{
  NOBODY,     // nothing has come since the program was loaded
  PROGRAM,    // the cell is a line of the program
  START,      // the preparation before the first tick
  COMPUTER,   // a movement in some tick
  HAND        // the user
};


// An element as it was when the value came from it
struct SourceValue
{
  std::string name;
  std::string value;
};


// Why an element holds what it holds: the last movement to it
struct Origin
{
  OriginKind kind = OriginKind::NOBODY;

  // The rest is only for START and COMPUTER
  std::vector<SourceValue> from = {};   // empty for a constant
  Cycle cycle = Cycle::FETCH;
  Word command = {};                    // that was performed, only in the execute cycle
  int commandAddress = -1;
  std::uint64_t tick = 0;
};


// "Register A" gives "register A", "MemoryCell_98" gives "cell 98"
std::string getReadableName(const std::string &element);

// The answer to "Why?" in simple words: the reason, and on the next line when it happened
std::string explain(const std::string &element, const std::string &value, const Origin &origin);
