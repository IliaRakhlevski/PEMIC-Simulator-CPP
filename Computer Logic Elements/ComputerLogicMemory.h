#pragma once
#include <vector>
#include "ComputerLogicElement.h"
#include "ComputerLogicBuffer.h"
#include "../Assembler Program/AssemblerLine.h"

#define MEMORY_CELL_SIZE 24


class ComputerLogicMemory : public ComputerLogicElement
{
  vector<ComputerLogicBuffer> m_Memory;

public:
  ComputerLogicMemory(const Notifier &notifier, size_t size, const char* name);
  void setCellValue(size_t index, const Assembler *value);
  Assembler* getCellValue(size_t index);
  const ComputerLogicBuffer& getCell(size_t index) const;
  void clearMemory();
};

