#include "ComputerLogicINTReg.h"



ComputerLogicINTReg::ComputerLogicINTReg(const Notifier &notifier, int type, size_t size, const char* name, int id) :
  ComputerLogicElement(notifier, type, name, id)
{
 // bits.reserve(size);
  bits.resize(size, false);
  clearValue();
}


void ComputerLogicINTReg::setValue(int ind, bool val)
{
  if (ind < 0 || ind > 256)
    return;

  bits[ind] = val;

  notifyChanged();
}


bool ComputerLogicINTReg::getValue(int ind) const
{
  return bits[ind];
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
  for (bool var : bits)
  {
    var = false;
  }
}


int ComputerLogicINTReg::GetMinOneBit()
{
	for (short i = 0; i < 256; i++)
	{
		if (bits[i] == true)
			return i;
	}
	return -1;
}


bool ComputerLogicINTReg::isAllElementsFalse()
{
  for (bool var : bits)
  {
    if (var == false)
      return true;
  }
  return false;
}


ComputerLogicINTReg::~ComputerLogicINTReg()
{
  clearValue();
}
