#pragma once
#include "ComputerLogicBuffer.h"
#include "ComputerLogicElement.h"
#include <string>
#include <vector>


// The main memory. An address without a cell causes std::out_of_range.
class ComputerLogicMemory : public ComputerLogicElement
{
  std::vector<ComputerLogicBuffer> m_Memory;

public:

  ComputerLogicMemory(const Notifier &notifier, int size, std::string name);

  void setCellValue(int address, const Assembler &value);
  const ComputerLogicBuffer& getCell(int address) const;
  void clearMemory();
};
