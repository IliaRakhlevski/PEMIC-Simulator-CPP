#include "Word.h"


Word Word::fromNumber(int number)
{
  return Word(static_cast<uint32_t>(number) & 0xFFFFFF, WordKind::DATA);
}


Word Word::fromCommand(Opcode opcode, bool indexed, int address)
{
  uint32_t bits = static_cast<uint32_t>(opcode) << 16;
  if (indexed)
    bits |= 1u << 15;
  bits |= static_cast<uint32_t>(address) & MAX_ADDRESS;

  return Word(bits, WordKind::COMMAND);
}


int Word::getNumber() const
{
  int number = static_cast<int>(bits);
  return number > MAX_NUMBER ? number - (1 << SIZE) : number;
}


std::string Word::getBitsText() const
{
  std::string text;
  for (int i = SIZE - 1; i >= 0; i--)
    text += ((bits >> i) & 1) ? '1' : '0';

  return text;
}
