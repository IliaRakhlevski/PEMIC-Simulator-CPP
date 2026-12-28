#pragma once
#include <memory>
#include "ComputerLogicElement.h"
#include "../Assembler Program/AssemblerLine.h"
using namespace std;


class ComputerLogicBuffer : public ComputerLogicElement
{
  size_t bufferSize;
  unique_ptr<Assembler> value;

public:
  ComputerLogicBuffer(const Notifier &notifier, int type, size_t size, const char* name, int id);
  size_t getBufferSize() const;
  int getValueType();
  void printElement() const;
  void clearValue();
  void setValue(const Assembler *new_value);   // keeps a copy
  Assembler* getValue() const;                 // the buffer remains the owner
  string getValueText() const override;
};

