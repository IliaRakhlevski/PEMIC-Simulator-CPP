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
  ComputerLogicBuffer(int type, size_t size, const char* name, int id);
  size_t getBufferSize() const;
  int getValueType();
  void printElement() const;
  void clearValue(bool notif = true);
  void setValue(Assembler *new_value, bool notif = true); 
  Assembler* getValue(bool notif = true); 
  virtual ~ComputerLogicBuffer();
  
};

