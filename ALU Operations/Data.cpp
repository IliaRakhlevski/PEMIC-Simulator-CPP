#include "Data.h"
#include <algorithm>


void Data::setNumber(int value)
{
  if (value < minNumber() || value > maxNumber())
    return;

  number = value;
  for (int i = 0; i <= getSignBit(); i++)
    bits[i] = (static_cast<uint32_t>(value) >> i) & 1;
}


void Data::clearBits(int first, int last)
{
  if (first < 0 || last > getSignBit() || first > last)
    return;

  std::fill(bits.begin() + first, bits.begin() + last + 1, uint8_t{ 0 });
  updateNumber();
}


// The sign bit has the weight of the smallest number, the others are positive
void Data::updateNumber()
{
  number = bits.back() == 1 ? minNumber() : 0;
  for (int i = 0; i < getSignBit(); i++)
    number += bits[i] << i;
}
