#pragma once
#include "ComputerLogicElement.h"
#include <string>
#include <vector>


// The interrupt register: bit N is set while interrupt N is waiting
class ComputerLogicINTReg : public ComputerLogicElement
{
  std::vector<bool> bits;

  bool isIndex(int index) const { return index >= 0 && index < static_cast<int>(bits.size()); }

public:

  ComputerLogicINTReg(const Notifier &notifier, int size, std::string name);

  void setValue(int index, bool value);    // a wrong index is ignored
  bool getValue(int index) const;
  void clearValue();

  const std::vector<bool>& getAllBits() const { return bits; }
  void setAllBits(const std::vector<bool> &newBits);   // of the same size

  bool isAllElementsFalse() const { return getMinOneBit() == -1; }
  int getMinOneBit() const;                // the lowest waiting interrupt, -1 if there is none
  std::string getValueText() const override;   // 256 characters, 0 or 1, interrupt 0 first
  std::string getBitsText() const override { return getValueText(); }
};
