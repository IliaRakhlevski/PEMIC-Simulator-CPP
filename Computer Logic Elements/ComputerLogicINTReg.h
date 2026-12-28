#pragma once
#include "ComputerLogicElement.h"
#include <vector>


class ComputerLogicINTReg : public ComputerLogicElement
{
	vector<bool> bits;

public:

  bool isAllElementsFalse() const;
  int GetMinOneBit() const;   // the lowest waiting interrupt, -1 if there is none
  ComputerLogicINTReg(const Notifier &notifier, int type, size_t size, const char* name, int id);
  void clearValue();
  void setValue(int ind, bool val);
  bool getValue(int ind) const;
  string getValueText() const override;   // 256 characters, 0 or 1
};

