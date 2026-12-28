#include "ComputerLogicINTReg.h"



ComputerLogicINTReg::ComputerLogicINTReg(int type, size_t size, char* name, int id) :
  ComputerLogicElement(type, name, id)
{
 // bits.reserve(size);
  bits.resize(size, false);
  clearValue();
}


void ComputerLogicINTReg::setValue(int ind, bool val, bool notif)
{
  if (ind < 0 || ind > 256)
    return;

  bits[ind] = val;

  if (notif)
  {
    ObserverParamsBitValue *observParams = new ObserverParamsBitValue( ind, val, this);
    notifyObservers(observParams);
  }
}


bool ComputerLogicINTReg::getValue(int ind, bool notif)
{
  if (notif)
  {
    ObserverParamsBitValue *observParams = new ObserverParamsBitValue(ind, bits[ind], this);
    notifyObservers(observParams);
  }
  return bits[ind];
}


void ComputerLogicINTReg::clearValue()
{
  for each (bool var in bits)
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
  for each (bool var in bits)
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
