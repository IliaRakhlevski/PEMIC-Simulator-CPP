#pragma once
#include <string>
#include "../Computer Logic Elements/Word.h"


// What is written after the name of a command
enum class OperandFormat
{
  NONE,             // SHL
  ADDRESS,          // JMP 100
  MODE_AND_ADDRESS  // LDA 0 99, the mode may be omitted: LDA 99
};


struct Instruction
{
  Opcode opcode;
  const char *name;
  OperandFormat operands;
};


// The only list of the commands of PEMIC.
// find...() return nullptr if there is no such command.
namespace InstructionTable
{
  const Instruction* findByName(const std::string &name);
  const Instruction* findByOpcode(Opcode opcode);

  // "LDA 0 99" for a command, "-5" for a number, "" for an empty word
  std::string getText(const Word &word);
}
