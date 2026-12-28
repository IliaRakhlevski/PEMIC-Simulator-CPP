#include "ComputerLogicMemory.h"
#include "Computer.h"
#include <cstdlib>



ComputerLogicMemory::ComputerLogicMemory(size_t size, const char* name, int id) : ComputerLogicElement(MEMORY, name, id)
{
  try
  {
    m_Memory.resize(size);
    for (int i = 0; i < (int)size; i++)
    {
      string c_str;
      c_str = "MemoryCell_" + to_string(i);
      m_Memory[i] = new ComputerLogicBuffer(MEM_CELL, MEMORY_CELL_SIZE, c_str.c_str(), MEMORY_CELL_ID + i);
      m_Memory[i]->clearValue();
      m_Memory[i]->registerObserver(NotificationsDispatcher::instance());
    }
  }
  catch (...)
  {
    Log::writeToLogWithElementName(ERROR, "Failed to create the memory", name);
    abort();
  }
}


void ComputerLogicMemory::clearMemory(bool delete_mem_cell)
{
  for (int i = 0; i < (int)m_Memory.size(); i++)
  {
    m_Memory[i]->clearValue();
    if(delete_mem_cell)
      delete m_Memory[i];
  }
}


bool ComputerLogicMemory::setCellValue(size_t index, Assembler *value, int valueType, bool notif)
{
  if (index >= m_Memory.size())
  {
    Log::writeToLogWithElementName(ERROR, "setCellValue(): Invalid cell index", getElementName());
    abort();
  }

  m_Memory[index]->setValue(value, notif);
  m_Memory[index]->getValue(false)->setCommandType(valueType);

  return true;
}


Assembler* ComputerLogicMemory::getCellValue(size_t index, bool notif)
{
  if (index >= m_Memory.size())
  {
    Log::writeToLogWithElementName(ERROR, "getCellValue(): Invalid cell index", getElementName());
    abort();
  }

  return m_Memory[index]->getValue(notif);
}


ComputerLogicMemory::~ComputerLogicMemory()
{
  clearMemory(true);
  m_Memory.clear();
}
