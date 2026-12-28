#pragma once
#include <cstdint>
#include <vector>


// A signed number as an array of bits in two's complement, the lowest bit first
class Data
{
  std::vector<uint8_t> bits;   // every element is 0 or 1
  int number = 0;

  int minNumber() const { return -(1 << getSignBit()); }
  int maxNumber() const { return (1 << getSignBit()) - 1; }

public:

  explicit Data(int length) : bits(length, 0) {}

  int getNumber() const { return number; }
  void setNumber(int value);            // ignored if the value does not fit

  const std::vector<uint8_t>& getBits() const { return bits; }
  std::vector<uint8_t>& getBits() { return bits; }
  int getSignBit() const { return static_cast<int>(bits.size()) - 1; }

  void clearBits(int first, int last);
  void updateNumber();                  // call it after changing the bits
};
