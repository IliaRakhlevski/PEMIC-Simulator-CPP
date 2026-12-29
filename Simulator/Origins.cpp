#include "Origins.h"
#include <utility>


Origins::Change Origins::set(const ComputerLogicElement &element, Origin origin)
{
  Record &record = records[&element];
  return { &element, std::exchange(record, std::make_shared<const Origin>(std::move(origin))) };
}


void Origins::undo(const std::vector<Change> &changes)
{
  for (auto change = changes.rbegin(); change != changes.rend(); ++change)
    records[change->element] = change->previous;
}


const Origin* Origins::find(const ComputerLogicElement &element) const
{
  const auto found = records.find(&element);
  return found != records.end() ? found->second.get() : nullptr;
}
