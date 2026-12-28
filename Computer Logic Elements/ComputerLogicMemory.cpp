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
}


void ComputerLogicMemory::setCellValue(int address, const Assembler &value)
{
  m_Memory.at(address).setValue(value);
}


const ComputerLogicBuffer& ComputerLogicMemory::getCell(int address) const
{
  return m_Memory.at(address);
}
