#pragma once
#include "../Assembler Program/AssemblerLine.h"
#include "ComputerLogicElement.h"
#include <memory>
#include <string>


// A register, a flag, a bus, a port or a memory cell. A new one holds 0.
class ComputerLogicBuffer : public ComputerLogicElement
{
  int bufferSize;                      // in bits
  std::unique_ptr<Assembler> value;    // never nullptr

public:

  ComputerLogicBuffer(const Notifier &notifier, ElementType type, int size, std::string name);

  int getBufferSize() const { return bufferSize; }

  void clearValue();
  void setValue(const Assembler &newValue);   // keeps a copy
  const Assembler& getValue() const { return *value; }

  int getNumber() const { return value->getNumber(); }
  const AssemblerCommand* getCommand() const { return value->asCommand(); }   // nullptr if it is a number
  std::string getValueText() const override { return value->toString(); }
};
