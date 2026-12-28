#pragma once
#include <vector>
#include "ComputerLogicElement.h"
#include "ComputerLogicBuffer.h"
#include "../Assembler Program/AssemblerLine.h"
#include "../Observer/NotificationsDispatcher.h"

#define MEMORY_CELL_SIZE 24


class ComputerLogicMemory : public ComputerLogicElement
{
  vector<ComputerLogicBuffer*> m_Memory;

public:
  ComputerLogicMemory(size_t size, const char* name, int id);
  bool setCellValue(size_t index, Assembler *value, int valueType, bool notif = true);
  Assembler* getCellValue(size_t index, bool notif = true);
  void clearMemory(bool delete_mem_cell = false);

  virtual ~ComputerLogicMemory();
};

