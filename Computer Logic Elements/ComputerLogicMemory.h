#pragma once
#include <vector>
#include "ComputerLogicElement.h"
#include "ComputerLogicBuffer.h"
#include "../Assembler Program/AssemblerLine.h"

#define MEMORY_CELL_SIZE 24


class ComputerLogicMemory : public ComputerLogicElement
{
  vector<ComputerLogicBuffer*> m_Memory;

public:
  ComputerLogicMemory(const Notifier &notifier, size_t size, const char* name, int id);
  bool setCellValue(size_t index, Assembler *value, int valueType);
  Assembler* getCellValue(size_t index);
  const ComputerLogicBuffer& getCell(size_t index) const;
  void clearMemory(bool delete_mem_cell = false);

  virtual ~ComputerLogicMemory();
};

