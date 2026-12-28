#include "InstructionTable.h"
#include <map>


// The dictionaries are filled from this list, so every command is written once
static const Instruction instructions[] =
{
  { Opcode::ADD,  "ADD",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::AND,  "AND",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::CMP,  "CMP",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::HLT,  "HLT",  OperandFormat::NONE },
  { Opcode::IN,   "IN",   OperandFormat::ADDRESS },
  { Opcode::IRET, "IRET", OperandFormat::NONE },
  { Opcode::JE,   "JE",   OperandFormat::ADDRESS },
  { Opcode::JG,   "JG",   OperandFormat::ADDRESS },
  { Opcode::JL,   "JL",   OperandFormat::ADDRESS },
  { Opcode::JMP,  "JMP",  OperandFormat::ADDRESS },
  { Opcode::LDA,  "LDA",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::LDX,  "LDX",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::LDSW, "LDSW", OperandFormat::MODE_AND_ADDRESS },
  { Opcode::OR,   "OR",   OperandFormat::MODE_AND_ADDRESS },
  { Opcode::OUT,  "OUT",  OperandFormat::ADDRESS },
  { Opcode::SHL,  "SHL",  OperandFormat::NONE },
  { Opcode::STA,  "STA",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::STSW, "STSW", OperandFormat::MODE_AND_ADDRESS },
  { Opcode::STX,  "STX",  OperandFormat::MODE_AND_ADDRESS },
  { Opcode::SUB,  "SUB",  OperandFormat::MODE_AND_ADDRESS }
};


const Instruction* InstructionTable::findByName(const std::string &name)
{
  static const std::map<std::string, const Instruction*> dictionary = []
  {
    std::map<std::string, const Instruction*> result;
    for (const Instruction &instruction : instructions)
      result[instruction.name] = &instruction;
    return result;
  }();

  auto found = dictionary.find(name);
  return found != dictionary.end() ? found->second : nullptr;
}


const Instruction* InstructionTable::findByOpcode(int opcode)
{
  static const std::map<int, const Instruction*> dictionary = []
  {
    std::map<int, const Instruction*> result;
    for (const Instruction &instruction : instructions)
      result[static_cast<int>(instruction.opcode)] = &instruction;
    return result;
  }();

  auto found = dictionary.find(opcode);
  return found != dictionary.end() ? found->second : nullptr;
}


std::string InstructionTable::getText(const Word &word)
{
  if (word.getKind() == WordKind::EMPTY)
    return "";

  const Instruction *instruction = nullptr;
  if (word.getKind() == WordKind::COMMAND)
    instruction = findByOpcode(word.getOpcode());

  if (instruction == nullptr)
    return std::to_string(word.getNumber());

  std::string text = instruction->name;
  if (instruction->operands == OperandFormat::MODE_AND_ADDRESS)
    text += word.isIndexed() ? " 1" : " 0";
  if (instruction->operands != OperandFormat::NONE)
    text += " " + std::to_string(word.getAddress());

  return text;
}
