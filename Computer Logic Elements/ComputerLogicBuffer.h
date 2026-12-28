#pragma once
#include <vector>
#include "ComputerLogicElement.h"
#include "../Assembler Program/AssemblerLine.h"
using namespace std;


class ComputerLogicBuffer : public ComputerLogicElement
{
  size_t bufferSize;
  Assembler *value;

public:
  ComputerLogicBuffer(const Notifier &notifier, int type, size_t size, const char* name, int id);
  size_t getBufferSize() const;
  int getValueType();
  void printElement() const;
  void clearValue();
  void setValue(Assembler *new_value); 
  Assembler* getValue() const; 
  string getValueText() const override;
  virtual ~ComputerLogicBuffer();
  
};

