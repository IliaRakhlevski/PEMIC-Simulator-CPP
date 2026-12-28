#include "Compiler.h"
#include "InstructionTable.h"
#include "../Computer Logic Elements/Word.h"
#include <cstdlib>
#include <map>


shared_ptr<PerformAssemblerCommand> Compiler::getCommandPerformFunc(int comm)
{
  // one object for every command, it is shared by all lines of the program
  static const map<int, shared_ptr<PerformAssemblerCommand>> performers =
  {
    { ADD,  make_shared<PerformAssemblerCommandADD>() },
    { AND,  make_shared<PerformAssemblerCommandAND>() },
    { CMP,  make_shared<PerformAssemblerCommandCMP>() },
    { HLT,  make_shared<PerformAssemblerCommandHLT>() },
    { IN,   make_shared<PerformAssemblerCommandIN>() },
    { IRET, make_shared<PerformAssemblerCommandIRET>() },
    { JE,   make_shared<PerformAssemblerCommandJE>() },
    { JG,   make_shared<PerformAssemblerCommandJG>() },
    { JL,   make_shared<PerformAssemblerCommandJL>() },
    { JMP,  make_shared<PerformAssemblerCommandJMP>() },
    { LDA,  make_shared<PerformAssemblerCommandLDA>() },
    { LDX,  make_shared<PerformAssemblerCommandLDX>() },
    { LDSW, make_shared<PerformAssemblerCommandLDSW>() },
    { OR,   make_shared<PerformAssemblerCommandOR>() },
    { OUT,  make_shared<PerformAssemblerCommandOUT>() },
    { SHL,  make_shared<PerformAssemblerCommandSHL>() },
    { STA,  make_shared<PerformAssemblerCommandSTA>() },
    { STSW, make_shared<PerformAssemblerCommandSTSW>() },
    { STX,  make_shared<PerformAssemblerCommandSTX>() },
    { SUB,  make_shared<PerformAssemblerCommandSUB>() }
  };

  auto found = performers.find(comm);
  return found != performers.end() ? found->second : nullptr;
}


int Compiler::getCommand(string line)
{
  const Instruction *instruction = InstructionTable::findByName(line);
  return instruction != nullptr ? static_cast<int>(instruction->opcode) : UNK;
}


vector<unique_ptr<AssemblerLine>> Compiler::CompileProgram(string program)
{
  vector<unique_ptr<AssemblerLine>> compiled_program;
  numErrors = 0;
  error = "";
  allErrors.clear();

  // devide program into lines
  string delimiterChars = "\r\n";
  vector<string> lines;
  StringUtils::split(lines, program, delimiterChars, false);
  vector<string> as_lines;
  
  for (string s : lines)
  {
    // check if all the charackters in string are spaces or 
    // this line is comment (comments start with ';')
    bool spaces = true;
    for (int i = 0; i < static_cast<int>(s.length()); i++)
    {
      if (s[i] != ' ')
      {
        // this line is comment
        if (s[i] == ';')
          spaces = true;
        else
          spaces = false;
        break;
      }
    }

    // not empty line, spaces or comment
    if (s != "" && s != "\r" && s != "\n" && !spaces)
    {
      // the line can be assembly line, add it to 
      // assembly lines list
      as_lines.push_back(s);
    }
  } // for each

  if (as_lines.size() >= 3) // minimal program is 3 lines
  {

    for (int i = 0; i < 2; i++)
    {
      as_lines[i] = StringUtils::trim(as_lines[i]);
      if (StringUtils::isAddress(as_lines[i]))
      {
        if (i == 0)
          startAddress = atoi(as_lines[i].c_str());
        else
          numLines = atoi(as_lines[i].c_str());
      }
      else
      {
        if (i == 0)
          allErrors.push_back("Error: First line of program must be start address");
        else
          allErrors.push_back("Error: Second line of program must be number of lines in program");
        numErrors++;
        return compiled_program;
      }
    }

    for (int i = 2; i < static_cast<int>(as_lines.size()); i++)
    {
      unique_ptr<AssemblerLine> al = compileAssemblerLineWithLocation(as_lines[i]);

      if (al == nullptr || al->getLineType() == ASSEMBER_UNKNOWN) // compilation error
      {
        string c_er;
        if (numErrors == 0)
          compiled_program.clear();
       
        c_er = "Error, line '" + as_lines[i] + "': " + error;
        allErrors.push_back(c_er);
        numErrors++;
      }
      else
      {
        if (numErrors == 0)
          compiled_program.push_back(std::move(al));
      }
    } // for
  }
  else
  {
    allErrors.push_back("Error: Program must have at least 3 lines of code");
    numErrors++;
    return compiled_program;
  }

  if (numLines != (as_lines.size() - 2))
  {
    allErrors.push_back("Error: Number of lines doesn't match the second line parameter");
    numErrors++;
  }

  return compiled_program;
}

string trim(const std::string& str, const std::string& whitespace)
{
  const auto strBegin = str.find_first_not_of(whitespace);
  if (strBegin == std::string::npos)
    return ""; // no content

  const auto strEnd = str.find_last_not_of(whitespace);
  const auto strRange = strEnd - strBegin + 1;

  return str.substr(strBegin, strRange);
}


unique_ptr<AssemblerLine> Compiler::compileAssemblerLineWithLocation(string line)
{
  unique_ptr<AssemblerLine> compiled_line;
  string location = "";
  string ass_line = "";
  error = "";

  string delimiterChars = " ";
  vector<string> parameters;
  StringUtils::split(parameters, line, delimiterChars, false);

  bool f_found = false;
  for (int i = 0; i < static_cast<int>(parameters.size()); i++)
  {
    if (parameters[i] != "")
    {
      if (!f_found)
      {
        location = parameters[i];
        f_found = true;
      }
      else
      {
        ass_line += parameters[i];
        ass_line += " ";
      }
    }
  }

  if (location != "")
  {
    if (StringUtils::isAddress(location) || StringUtils::isAddressing(location))
    {
      compiled_line = compileAssemblerLineWithoutLocation(ass_line);
      if (compiled_line != nullptr)
      {
        compiled_line->setLineLocation(static_cast<size_t>(atoi(location.c_str())));
        ass_line = StringUtils::trim(ass_line);
        compiled_line->getAssembler()->setCommandString(ass_line);
      }
    }
    else error = "Command location error";
  }
  else
    error = "Command location error";

  return compiled_line;
}


unique_ptr<AssemblerLine> Compiler::compileAssemblerLineWithoutLocation(string line)
{
  vector<Operand> opers;
  unique_ptr<AssemblerLine> compiled_line;
  error = "";

  string delimiterChars = " ";
  vector<string> parameters;
  StringUtils::split(parameters, line, delimiterChars, false);

  // find operands and their types
  for (int i = 0; i < static_cast<int>(parameters.size()); i++)
  {
    if (parameters[i] != "")
    {
      Operand op;
      if (StringUtils::isNumber(parameters[i]))  // if number
      {
        if (StringUtils::isAddress(parameters[i]))
        {
          if (StringUtils::isAddressing(parameters[i]))  // can be addressing and addressing mode 
          {
            op.opType = OP_TYPE_NUMBER_ADDRESS_ADDRESSING;
          }
          else  // address or number 
          {
            op.opType = OP_TYPE_NUMBER_ADDRESS;
          }
        }
        else // number only 
        {
          op.opType = OP_TYPE_NUMBER;
        }
      }
	  else if (getCommand(parameters[i]) != UNK)  // command
      {
        op.opType = OP_TYPE_COMMAND;
      }
      else  // unknown operand
        op.opType = OP_TYPE_UNKNOWN;

      op.opString = parameters[i];
    //  opers.insert(opers.end(), op);
      opers.push_back(op);
    }
  } // end for

    // 1 operand
  if (opers.size() == 1)
    compiled_line = compileAssemblerLineWithOneOper(opers);
  // 2 operands
  else if (opers.size() == 2)
    compiled_line = compileAssemblerLineWithTwoOpers(opers);
  // 3 operands
  else if (opers.size() == 3)
    compiled_line = compileAssemblerLineWithThreeOpers(opers);
  else
    error = "Wrong number of operands";

  return compiled_line;
}


unique_ptr<AssemblerLine> Compiler::compileAssemblerLineWithThreeOpers(vector<Operand> &opers)
{
  unique_ptr<AssemblerLine> compiled_line;

  if (opers[0].opType == OP_TYPE_COMMAND)
  {
    if (opers[0].opString != "HLT" && opers[0].opString != "IRET" && opers[0].opString != "SHL")
    {
      if (opers[0].opString != "JMP" && opers[0].opString != "JL" && opers[0].opString != "JG" && opers[0].opString != "JE"
        && opers[0].opString != "IN" && opers[0].opString != "OUT")
      {
        if (opers[1].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
        {
          if (opers[2].opType == OP_TYPE_NUMBER_ADDRESS ||
            opers[2].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
          {
            int addressing = opers[1].opString == "0" ? DIRECT_ADDRESSING : INDIRECT_ADDRESSING;
            int command = getCommand(opers[0].opString);
            auto com_line = make_unique<AssemblerCommand>(command,
              addressing, static_cast<size_t>(atoi(opers[2].opString.c_str())),
              getCommandPerformFunc(command));
            com_line->setCommandType(command);
            compiled_line = make_unique<AssemblerLine>(0, std::move(com_line));
          }
          else
            error = "Third operand must be address";
        }
        else
          error = "Second operand must be addressing mode 0 or 1";
      }
      else
        error = "Command has one parameter only";
    }
    else
      error = "Command has no parameters";
  }
  else
    error = "First operand must be command";

  return compiled_line;
}


unique_ptr<AssemblerLine> Compiler::compileAssemblerLineWithTwoOpers(vector<Operand> &opers)
{
  unique_ptr<AssemblerLine> compiled_line;

  if (opers[0].opType == OP_TYPE_COMMAND)
  {
    if (opers[0].opString != "HLT" && opers[0].opString != "IRET" && opers[0].opString != "SHL")
    {
      if (opers[1].opType == OP_TYPE_NUMBER_ADDRESS ||
        opers[1].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
      {
        int command = getCommand(opers[0].opString);
        auto com_line = make_unique<AssemblerCommand>(command,
          DIRECT_ADDRESSING, static_cast<size_t>(atoi(opers[1].opString.c_str())),
          getCommandPerformFunc(command));
        com_line->setCommandType(command);
        compiled_line = make_unique<AssemblerLine>(0, std::move(com_line));
      }
      else
        error = "Second operand must be address";
    }
    else
      error = "Command has no parameters";
  }
  else
    error = "First operand must be command";

  return compiled_line;
}


unique_ptr<AssemblerLine> Compiler::compileAssemblerLineWithOneOper(vector<Operand> &opers)
{
  unique_ptr<AssemblerLine> compiled_line;

  if (opers[0].opType == OP_TYPE_NUMBER ||
    opers[0].opType == OP_TYPE_NUMBER_ADDRESS ||
    opers[0].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
  {
    int number = 0;
    if (!StringUtils::toInt(opers[0].opString, number) || number < Word::MIN_NUMBER || number > Word::MAX_NUMBER)
    {
      error = "Data value must be in range " + to_string(Word::MIN_NUMBER) + " ... " + to_string(Word::MAX_NUMBER);
      return compiled_line;
    }
    auto data_line = make_unique<AssemblerData>(number);
    compiled_line = make_unique<AssemblerLine>(0, std::move(data_line));
  }
  else if (opers[0].opType == OP_TYPE_COMMAND)
  {
    if (opers[0].opString == "HLT" || opers[0].opString == "IRET" || opers[0].opString == "SHL")
    {
      int command = getCommand(opers[0].opString);
      auto com_line = make_unique<AssemblerCommand>(command, DIRECT_ADDRESSING, 0, getCommandPerformFunc(command));
      com_line->setCommandType(command);
      compiled_line = make_unique<AssemblerLine>(0, std::move(com_line));
    }
    else
      error = "Command has parameters";
  }
  else
    error = "Operand must be number or command that has no parameters";

  return compiled_line;
}


CompiledProgram Compiler::getCompiledProgram(string program)
{
  Compiler compiler;
  CompiledProgram comp_prog;

  comp_prog.compiledProgram = compiler.CompileProgram(program);
  comp_prog.Errors = compiler.allErrors;
  comp_prog.numErrors = compiler.numErrors;
  comp_prog.numLines = compiler.numLines;
  comp_prog.startAddress = compiler.startAddress;

  return comp_prog;
}
