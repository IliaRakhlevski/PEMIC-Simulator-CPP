#pragma once
#include "../Computer Logic Elements/ComputerLogicElement.h"
#include "Origin.h"
#include <memory>
#include <unordered_map>
#include <vector>


// Remembers for every element where its last value came from. Each change can
// be undone, so after a step back the answers are right again.
class Origins
{
  using Record = std::shared_ptr<const Origin>;   // shared by the table and the history, never changes

public:

  // What to do to undo one change
  struct Change
  {
    const ComputerLogicElement *element;
    Record previous;   // null: there was none
  };

  Change set(const ComputerLogicElement &element, Origin origin);
  void undo(const std::vector<Change> &changes);   // the newest is the last one
  void clear() { records.clear(); }

  const Origin* find(const ComputerLogicElement &element) const;   // null if nothing has come yet

private:

  std::unordered_map<const ComputerLogicElement*, Record> records;
};
