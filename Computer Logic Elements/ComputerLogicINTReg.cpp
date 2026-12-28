#include "ComputerLogicINTReg.h"
#include <algorithm>



ComputerLogicINTReg::ComputerLogicINTReg(const Notifier &notifier, int type, size_t size, const char* name, int id) :
  ComputerLogicElement(notifier, type, name, id), bits(size, false)
{
}


void ComputerLogicINTReg::setValue(int ind, bool val)
{
  if (ind < 0 || ind >= static_cast<int>(bits.size()))
    return;

  bits[ind] = val;

  notifyChanged();
}


bool ComputerLogicINTReg::getValue(int ind) const
{
  return ind >= 0 && ind < static_cast<int>(bits.size()) && bits[ind];
}


string ComputerLogicINTReg::getValueText() const
{
  string text;
  for (bool bit : bits)
    text += bit ? '1' : '0';
  return text;
}


void ComputerLogicINTReg::clearValue()
{
  if (isAllElementsFalse())   // already clear
    return;

  fill(bits.begin(), bits.end(), false);
  notifyChanged();
}


int ComputerLogicINTReg::GetMinOneBit() const
{
  const auto found = find(bits.begin(), bits.end(), true);
  return found != bits.end() ? static_cast<int>(found - bits.begin()) : -1;
}


bool ComputerLogicINTReg::isAllElementsFalse() const
{
  return GetMinOneBit() == -1;
}
