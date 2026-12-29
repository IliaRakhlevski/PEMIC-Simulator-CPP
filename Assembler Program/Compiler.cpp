#include "Compiler.h"
#include "InstructionTable.h"
#include "StringUtils.h"
#include <algorithm>
#include <utility>


namespace
{
  int toNumber(const std::string &text)   // the text has been checked
  {
    int number = 0;
    StringUtils::toInt(text, number);
    return number;
  }


  OperandFormat getFormat(const std::string &command)   // the command has been checked
  {
    return InstructionTable::findByName(command)->operands;
  }


  struct SourceLine
  {
    std::string text;
    int number;   // from 1
  };


  bool isEmptyOrComment(const std::string &line)
  {
    const std::size_t first = line.find_first_not_of(' ');
    return first == std::string::npos || line[first] == ';';
  }


  // The lines with code. The others are skipped, but they are counted.
  std::vector<SourceLine> getCodeLines(const std::string &program)
  {
    std::vector<SourceLine> lines;
    std::size_t start = 0;
    for (int number = 1; start <= program.size(); number++)
    {
      const std::size_t end = std::min(program.find_first_of("\r\n", start), program.size());
      std::string text = program.substr(start, end - start);
      if (!isEmptyOrComment(text))
        lines.push_back({ std::move(text), number });

      start = program.compare(end, 2, "\r\n") == 0 ? end + 2 : end + 1;
    }
    return lines;
  }
}


CompiledProgram Compiler::getCompiledProgram(const std::string &program)
{
  return Compiler().compileProgram(program);
}


CompiledCell Compiler::getCompiledCell(const std::string &text)
{
  const std::vector<std::string> parts = StringUtils::split(text, " ");
  if (parts.empty())
    return {};

  Compiler compiler;
  const Content content = compiler.compileContent(getOperands(parts, 0));
  if (!content)
    return { Word(), compiler.error };
  return { *content, "" };
}


CompiledProgram Compiler::compileProgram(const std::string &program)
{
  CompiledProgram compiled;

  const std::vector<SourceLine> lines = getCodeLines(program);

  if (lines.size() < 3)
  {
    compiled.errors.push_back({ "Error: Program must have at least 3 lines of code", 0 });
    return compiled;
  }

  const std::string start = StringUtils::trim(lines[0].text);
  if (!StringUtils::isAddress(start))
  {
    compiled.errors.push_back({ "Error: First line of program must be start address", lines[0].number });
    return compiled;
  }
  compiled.startAddress = toNumber(start);

  const std::string count = StringUtils::trim(lines[1].text);
  if (!StringUtils::isAddress(count))
  {
    compiled.errors.push_back({ "Error: Second line of program must be number of lines in program", lines[1].number });
    return compiled;
  }

  for (std::size_t i = 2; i < lines.size(); i++)
  {
    if (!compileLine(lines[i].text, compiled.lines))
      compiled.errors.push_back({ "Error, line '" + lines[i].text + "': " + error, lines[i].number });
  }

  if (!compiled.errors.empty())
    compiled.lines.clear();

  if (static_cast<std::size_t>(toNumber(count)) != lines.size() - 2)
    compiled.errors.push_back({ "Error: Number of lines doesn't match the second line parameter", lines[1].number });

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

  Content content = compileContent(getOperands(parts, 1));
  if (!content)
    return false;

  lines.push_back({ toNumber(parts[0]), *content });
  return true;
}


Compiler::Operands Compiler::getOperands(const std::vector<std::string> &parts, std::size_t first)
{
  Operands operands;
  for (std::size_t i = first; i < parts.size(); i++)
    operands.push_back({ getOperandType(parts[i]), parts[i] });
  return operands;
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
  return std::nullopt;
}


Compiler::Content Compiler::createCommand(const Operand &command, bool indexed, int address)
{
  return Word::fromCommand(InstructionTable::findByName(command.text)->opcode, indexed, address);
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
    if (getFormat(operand.text) != OperandFormat::NONE)
      return fail("Command has parameters");
    return createCommand(operand, false, 0);
  }

  int number = 0;
  if (!StringUtils::toInt(operand.text, number) || number < Word::MIN_NUMBER || number > Word::MAX_NUMBER)
    return fail("Data value must be in range " + std::to_string(Word::MIN_NUMBER) + " ... " + std::to_string(Word::MAX_NUMBER));

  return Word::fromNumber(number);
}


// a command and its address
Compiler::Content Compiler::compileTwoOperands(const Operands &operands)
{
  if (operands[0].type != OperandType::COMMAND)
    return fail("First operand must be command");
  if (getFormat(operands[0].text) == OperandFormat::NONE)
    return fail("Command has no parameters");
  if (!operands[1].isAddress())
    return fail("Second operand must be address");

  return createCommand(operands[0], false, toNumber(operands[1].text));
}


// a command, its addressing mode and its address
Compiler::Content Compiler::compileThreeOperands(const Operands &operands)
{
  if (operands[0].type != OperandType::COMMAND)
    return fail("First operand must be command");
  if (getFormat(operands[0].text) == OperandFormat::NONE)
    return fail("Command has no parameters");
  if (getFormat(operands[0].text) == OperandFormat::ADDRESS)
    return fail("Command has one parameter only");
  if (operands[1].type != OperandType::NUMBER_ADDRESS_ADDRESSING)
    return fail("Second operand must be addressing mode 0 or 1");
  if (!operands[2].isAddress())
    return fail("Third operand must be address");

  return createCommand(operands[0], toNumber(operands[1].text) == 1, toNumber(operands[2].text));
}
