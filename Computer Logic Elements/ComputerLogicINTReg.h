#pragma once
#include "ComputerLogicElement.h"
#include <vector>


class ComputerLogicINTReg : public ComputerLogicElement
{
	vector<bool> bits;

public:

  bool isAllElementsFalse();
  int ComputerLogicINTReg::GetMinOneBit(); 
  ComputerLogicINTReg(int type, size_t size, char* name, int id);
  virtual ~ComputerLogicINTReg();
  void clearValue();
  void setValue(int ind, bool val, bool notif = true);
  bool getValue(int ind, bool notif = true);
};

