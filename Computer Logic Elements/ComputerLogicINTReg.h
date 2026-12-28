#pragma once
#include "ComputerLogicElement.h"
#include <vector>


class ComputerLogicINTReg : public ComputerLogicElement
{
	vector<bool> bits;

public:

  bool isAllElementsFalse();
  int GetMinOneBit(); 
  ComputerLogicINTReg(const Notifier &notifier, int type, size_t size, const char* name, int id);
  virtual ~ComputerLogicINTReg();
  void clearValue();
  void setValue(int ind, bool val);
  bool getValue(int ind) const;
  string getValueText() const override;   // 256 characters, 0 or 1
};

