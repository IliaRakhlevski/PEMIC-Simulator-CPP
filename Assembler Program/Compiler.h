#pragma once
#include "CompiledProgram.h"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>


// One object compiles one text
class Compiler
{
  // what an operand can be
  enum class OperandType
  {
    NUMBER,                        // only a number
    NUMBER_ADDRESS,                // a number or an address
    NUMBER_ADDRESS_ADDRESSING,     // a number, an address or an addressing mode
    COMMAND,
    UNKNOWN
  };

  struct Operand
  {
    OperandType type;
    std::string text;

    bool isAddress() const;
  };

  using Operands = std::vector<Operand>;
  using Content = std::optional<Word>;   // nothing if the line is wrong, see 'error'

  std::string error;   // why the last line is wrong

  CompiledProgram compileProgram(const std::string &program);
  static Operands getOperands(const std::vector<std::string> &parts, std::size_t first);
  bool compileLine(const std::string &line, std::vector<AssemblerLine> &lines);
  Content compileContent(const Operands &operands);
  Content compileOneOperand(const Operands &operands);
  Content compileTwoOperands(const Operands &operands);
  Content compileThreeOperands(const Operands &operands);
  Content fail(const std::string &reason);

  static OperandType getOperandType(const std::string &text);
  static Content createCommand(const Operand &command, bool indexed, int address);

public:

  static CompiledProgram getCompiledProgram(const std::string &program);

  // What is written in one cell: a command, a number or nothing
  static CompiledCell getCompiledCell(const std::string &text);
};
