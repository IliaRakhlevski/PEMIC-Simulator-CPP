#include "ComputerLogicMemory.h"
#include <cstdlib>



ComputerLogicMemory::ComputerLogicMemory(const Notifier &notifier, size_t size, const char* name) : ComputerLogicElement(notifier, MEMORY, name)
{
  try
  {
    m_Memory.reserve(size);
    for (int i = 0; i < (int)size; i++)
    {
      string c_str;
      c_str = "MemoryCell_" + to_string(i);
      m_Memory.emplace_back(notifier, MEM_CELL, MEMORY_CELL_SIZE, c_str.c_str());
      m_Memory.back().clearValue();
    }
  }
  catch (...)
  {
    Log::writeToLogWithElementName(ERROR, "Failed to create the memory", name);
    abort();
  }
}


void ComputerLogicMemory::clearMemory()
{
  for (ComputerLogicBuffer &cell : m_Memory)
    cell.clearValue();
}


void ComputerLogicMemory::setCellValue(size_t index, const Assembler *value)
{
  if (index >= m_Memory.size())
  {
    Log::writeToLogWithElementName(ERROR, "setCellValue(): Invalid cell index", getElementName());
    abort();
  }

  m_Memory[index].setValue(value);
}


const ComputerLogicBuffer& ComputerLogicMemory::getCell(size_t index) const
{
  if (index >= m_Memory.size())
  {
    Log::writeToLogWithElementName(ERROR, "getCell(): Invalid cell index", getElementName());
    abort();
  }

  return m_Memory[index];
}


Assembler* ComputerLogicMemory::getCellValue(size_t index)
{
  return getCell(index).getValue();
}
