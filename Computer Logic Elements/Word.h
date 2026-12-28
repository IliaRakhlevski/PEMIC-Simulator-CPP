#pragma once
#include <cstdint>
#include <string>


// Operation codes of PEMIC, as in the book (they are hexadecimal there too)
enum class Opcode
{
  ADD  = 0x00,
  AND  = 0x01,
  CMP  = 0x02,
  HLT  = 0x03,
  IN   = 0x04,
  IRET = 0x05,
  JE   = 0x06,
  JG   = 0x07,
  JL   = 0x08,
  JMP  = 0x09,
  LDA  = 0x0A,
  LDX  = 0x0B,
  LDSW = 0x0C,
  OR   = 0x0D,
  OUT  = 0x0E,
  SHL  = 0x0F,
  STA  = 0x10,
  STSW = 0x11,
  STX  = 0x12,
  SUB  = 0x13
};


// What a word was loaded as. The real PEMIC has no such mark: there the same
// bits are a command when they are fetched and a number when they are used as
// an operand. The simulator needs it to report errors and to show the text.
// It never takes part in calculations.
enum class WordKind
{
  EMPTY,
  DATA,
  COMMAND
};


// A word of 24 bits: the content of a register, a bus or a memory cell.
// A narrower element, such as PC, uses the lowest bits.
//
// A number is kept in two's complement. The fields of a command are
//
//   bits 16..23  opcode
//   bit  15      IX, the addressing mode: 0 - direct, 1 - indexed (X is added)
//   bits 0..14   AD, the address
class Word
{
  uint32_t bits = 0;
  WordKind kind = WordKind::EMPTY;

  Word(uint32_t _bits, WordKind _kind) : bits(_bits), kind(_kind) {}

public:

  static constexpr int SIZE = 24;
  static constexpr int MIN_NUMBER = -(1 << (SIZE - 1));      // -8388608
  static constexpr int MAX_NUMBER = (1 << (SIZE - 1)) - 1;   //  8388607
  static constexpr int MAX_ADDRESS = 0x7FFF;                 //  32767

  Word() = default;     // an empty word

  // The caller checks the range; what does not fit is cut off, as in a register
  static Word fromNumber(int number);
  static Word fromCommand(Opcode opcode, bool indexed, int address);

  WordKind getKind() const { return kind; }
  bool isCommand() const { return kind == WordKind::COMMAND; }
  bool isEmpty() const { return kind == WordKind::EMPTY; }
  uint32_t getBits() const { return bits; }
  std::string getBitsText() const;       // 24 characters, the highest bit first

  int getNumber() const;                 // the bits as a signed number

  Opcode getOpcode() const { return static_cast<Opcode>(bits >> 16); }   // of a number: may be unknown
  bool isIndexed() const { return ((bits >> 15) & 1) != 0; }
  int getAddress() const { return static_cast<int>(bits & MAX_ADDRESS); }
  int getLowBits(int count) const { return static_cast<int>(bits & ((1u << count) - 1)); }   // 0 or more

  bool operator==(const Word &other) const { return bits == other.bits && kind == other.kind; }
  bool operator!=(const Word &other) const { return !(*this == other); }
};
