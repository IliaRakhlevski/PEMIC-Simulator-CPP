#include "ComputerLogicMemory.h"
#include <utility>


ComputerLogicMemory::ComputerLogicMemory(const Notifier &notifier, int size, std::string name) :
  ComputerLogicElement(notifier, ElementType::MEMORY, std::move(name))
{
  m_Memory.reserve(size);
  for (int i = 0; i < size; i++)
    m_Memory.emplace_back(notifier, ElementType::MEM_CELL, Word::SIZE, "MemoryCell_" + std::to_string(i));
}


void ComputerLogicMemory::clearMemory()
{
  for (ComputerLogicBuffer &cell : m_Memory)
    cell.clearValue();
  isRecording = false;
}


void ComputerLogicMemory::setCellValue(int address, const Word &value)
{
  ComputerLogicBuffer &cell = m_Memory.at(address);
  if (isRecording)
    changes.push_back({ address, cell.getValue() });
  cell.setValue(value);
}


void ComputerLogicMemory::startRecording()
{
  isRecording = true;
  changes.clear();
}


std::vector<CellChange> ComputerLogicMemory::takeChanges()
{
  return std::exchange(changes, {});
}


// The newest first: a cell may have been changed more than once
void ComputerLogicMemory::undo(const std::vector<CellChange> &undone)
{
  for (auto change = undone.rbegin(); change != undone.rend(); ++change)
    m_Memory.at(change->address).setValue(change->previous);
}


const ComputerLogicBuffer& ComputerLogicMemory::getCell(int address) const
{
  return m_Memory.at(address);
}
