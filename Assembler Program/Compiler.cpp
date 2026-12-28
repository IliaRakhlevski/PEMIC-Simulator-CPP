#include "Compiler.h"
#include "InstructionTable.h"
#include "PerformAssemblerCommand.h"
#include "StringUtils.h"
#include <map>
#include <utility>


namespace
{
  int toNumber(const std::string &text)   // the text has been checked
  {
    int number = 0;
    StringUtils::toInt(text, number);
    return number;
  }


  bool hasNoOperands(const std::string &command)
  {
    return command == "HLT" || command == "IRET" || command == "SHL";
  }


  bool hasNoAddressing(const std::string &command)
  {
    return command == "JMP" || command == "JL" || command == "JG" || command == "JE"
      || command == "IN" || command == "OUT";
  }


  bool isEmptyOrComment(const std::string &line)
  {
    const std::size_t first = line.find_first_not_of(' ');
    return first == std::string::npos || line[first] == ';';
  }
}


std::shared_ptr<const PerformAssemblerCommand> Compiler::getCommandPerformer(Opcode opcode)
{
  // one object for every command, it is shared by all lines of the program
  static const std::map<Opcode, std::shared_ptr<const PerformAssemblerCommand>> performers =
  {
    { Opcode::ADD,  std::make_shared<PerformAssemblerCommandADD>() },
    { Opcode::AND,  std::make_shared<PerformAssemblerCommandAND>() },
    { Opcode::CMP,  std::make_shared<PerformAssemblerCommandCMP>() },
    { Opcode::HLT,  std::make_shared<PerformAssemblerCommandHLT>() },
    { Opcode::IN,   std::make_shared<PerformAssemblerCommandIN>() },
    { Opcode::IRET, std::make_shared<PerformAssemblerCommandIRET>() },
    { Opcode::JE,   std::make_shared<PerformAssemblerCommandJE>() },
    { Opcode::JG,   std::make_shared<PerformAssemblerCommandJG>() },
    { Opcode::JL,   std::make_shared<PerformAssemblerCommandJL>() },
    { Opcode::JMP,  std::make_shared<PerformAssemblerCommandJMP>() },
    { Opcode::LDA,  std::make_shared<PerformAssemblerCommandLDA>() },
    { Opcode::LDX,  std::make_shared<PerformAssemblerCommandLDX>() },
    { Opcode::LDSW, std::make_shared<PerformAssemblerCommandLDSW>() },
    { Opcode::OR,   std::make_shared<PerformAssemblerCommandOR>() },
    { Opcode::OUT,  std::make_shared<PerformAssemblerCommandOUT>() },
    { Opcode::SHL,  std::make_shared<PerformAssemblerCommandSHL>() },
    { Opcode::STA,  std::make_shared<PerformAssemblerCommandSTA>() },
    { Opcode::STSW, std::make_shared<PerformAssemblerCommandSTSW>() },
    { Opcode::STX,  std::make_shared<PerformAssemblerCommandSTX>() },
    { Opcode::SUB,  std::make_shared<PerformAssemblerCommandSUB>() }
  };

  return performers.at(opcode);
}


CompiledProgram Compiler::getCompiledProgram(const std::string &program)
{
  return Compiler().compileProgram(program);
}


CompiledProgram Compiler::compileProgram(const std::string &program)
{
  CompiledProgram compiled;

  std::vector<std::string> lines;
  for (std::string &line : StringUtils::split(program, "\r\n"))
  {
    if (!isEmptyOrComment(line))
      lines.push_back(std::move(line));
  }

  if (lines.size() < 3)
  {
    compiled.errors.push_back("Error: Program must have at least 3 lines of code");
    return compiled;
  }

  const std::string start = StringUtils::trim(lines[0]);
  if (!StringUtils::isAddress(start))
  {
    compiled.errors.push_back("Error: First line of program must be start address");
    return compiled;
  }
  compiled.startAddress = toNumber(start);

  const std::string count = StringUtils::trim(lines[1]);
  if (!StringUtils::isAddress(count))
  {
    compiled.errors.push_back("Error: Second line of program must be number of lines in program");
    return compiled;
  }

  for (std::size_t i = 2; i < lines.size(); i++)
  {
    if (!compileLine(lines[i], compiled.lines))
      compiled.errors.push_back("Error, line '" + lines[i] + "': " + error);
  }

  if (!compiled.errors.empty())
    compiled.lines.clear();

  if (static_cast<std::size_t>(toNumber(count)) != lines.size() - 2)
    compiled.errors.push_back("Error: Number of lines doesn't match the second line parameter");

  return compiled;
}


// "100 LDA 0 99": the address of the line and what is written there
bool Compiler::compileLine(const std::string &line, std::vector<AssemblerLine> &lines)
{
  const std::vector<std::string> parts = StringUtils::split(line, " ");
  if (parts.empty() || !StringUtils::isAddress(parts[0]))
  {
    error = "Command location error";
    return false;
  }

  Operands operands;
  for (std::size_t i = 1; i < parts.size(); i++)
    operands.push_back({ getOperandType(parts[i]), parts[i] });

  Content content = compileContent(operands);
  if (content == nullptr)
    return false;

  lines.emplace_back(toNumber(parts[0]), std::move(content));
  return true;
}


Compiler::OperandType Compiler::getOperandType(const std::string &text)
{
  if (StringUtils::isAddressing(text))
    return OperandType::NUMBER_ADDRESS_ADDRESSING;
  if (StringUtils::isAddress(text))
    return OperandType::NUMBER_ADDRESS;
  if (StringUtils::isNumber(text))
    return OperandType::NUMBER;
  if (InstructionTable::findByName(text) != nullptr)
    return OperandType::COMMAND;
  return OperandType::UNKNOWN;
}


bool Compiler::Operand::isAddress() const
{
  return type == OperandType::NUMBER_ADDRESS || type == OperandType::NUMBER_ADDRESS_ADDRESSING;
}


Compiler::Content Compiler::fail(const std::string &reason)
{
  error = reason;
  return nullptr;
}


Compiler::Content Compiler::createCommand(const Operands &operands, Addressing addressing, int address)
{
  std::string text = operands[0].text;
  for (std::size_t i = 1; i < operands.size(); i++)
    text += " " + operands[i].text;

  const Opcode opcode = InstructionTable::findByName(operands[0].text)->opcode;
  return std::make_unique<AssemblerCommand>(opcode, addressing, address, getCommandPerformer(opcode), std::move(text));
}


Compiler::Content Compiler::compileContent(const Operands &operands)
{
  switch (operands.size())
  {
    case 1:  return compileOneOperand(operands);
    case 2:  return compileTwoOperands(operands);
    case 3:  return compileThreeOperands(operands);
    default: return fail("Wrong number of operands");
  }
}


// a number, or a command without operands
Compiler::Content Compiler::compileOneOperand(const Operands &operands)
{
  const Operand &operand = operands[0];

  if (operand.type == OperandType::UNKNOWN)
    return fail("Operand must be number or command that has no parameters");

  if (operand.type == OperandType::COMMAND)
  {
    if (!hasNoOperands(operand.text))
      return fail("Command has parameters");
    return createCommand(operands, Addressing::DIRECT, 0);
  }

  int number = 0;
  if (!StringUtils::toInt(operand.text, number) || number < Word::MIN_NUMBER || number > Word::MAX_NUMBER)
    return fail("Data value must be in range " + std::to_string(Word::MIN_NUMBER) + " ... " + std::to_string(Word::MAX_NUMBER));

  return std::make_unique<AssemblerData>(number);
}


// a command and its address
Compiler::Content Compiler::compileTwoOperands(const Operands &operands)
{
  if (operands[0].type != OperandType::COMMAND)
    return fail("First operand must be command");
  if (hasNoOperands(operands[0].text))
    return fail("Command has no parameters");
  if (!operands[1].isAddress())
    return fail("Second operand must be address");

  return createCommand(operands, Addressing::DIRECT, toNumber(operands[1].text));
}


// a command, its addressing mode and its address
Compiler::Content Compiler::compileThreeOperands(const Operands &operands)
{
  if (operands[0].type != OperandType::COMMAND)
    return fail("First operand must be command");
  if (hasNoOperands(operands[0].text))
    return fail("Command has no parameters");
  if (hasNoAddressing(operands[0].text))
    return fail("Command has one parameter only");
  if (operands[1].type != OperandType::NUMBER_ADDRESS_ADDRESSING)
    return fail("Second operand must be addressing mode 0 or 1");
  if (!operands[2].isAddress())
    return fail("Third operand must be address");

  const Addressing addressing = toNumber(operands[1].text) == 0 ? Addressing::DIRECT : Addressing::INDIRECT;
  return createCommand(operands, addressing, toNumber(operands[2].text));
}
