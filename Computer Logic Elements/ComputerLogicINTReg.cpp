#include "ComputerLogicINTReg.h"
#include <algorithm>
#include <utility>


ComputerLogicINTReg::ComputerLogicINTReg(const Notifier &notifier, int size, std::string name) :
  ComputerLogicElement(notifier, ElementType::REGISTER, std::move(name)), bits(size, false)
{
}


void ComputerLogicINTReg::setValue(int index, bool value)
{
  if (!isIndex(index))
    return;

  bits[index] = value;
  notifyChanged();
}


bool ComputerLogicINTReg::getValue(int index) const
{
  return isIndex(index) && bits[index];
}


void ComputerLogicINTReg::clearValue()
{
  if (isAllElementsFalse())   // already clear
    return;

  std::fill(bits.begin(), bits.end(), false);
  notifyChanged();
}


void ComputerLogicINTReg::setAllBits(const std::vector<bool> &newBits)
{
  if (bits == newBits)
    return;

  bits = newBits;
  notifyChanged();
}


int ComputerLogicINTReg::getMinOneBit() const
{
  const auto found = std::find(bits.begin(), bits.end(), true);
  return found != bits.end() ? static_cast<int>(found - bits.begin()) : -1;
}


std::string ComputerLogicINTReg::getValueText() const
{
  std::string text;
  for (bool bit : bits)
    text += bit ? '1' : '0';
  return text;
}
