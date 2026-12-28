#include "Compiler.h"


PerformAssemblerCommand* Compiler::getCommandPerformFunc(int comm)
{
  PerformAssemblerCommand  *perfComm = NULL;

  switch (comm)
  {
  case ADD:
    perfComm = new PerformAssemblerCommandADD;
    break;
  case AND:
    perfComm = new PerformAssemblerCommandAND;
    break;
  case CMP:
    perfComm = new PerformAssemblerCommandCMP;
    break;
  case HLT:
    perfComm = new PerformAssemblerCommandHLT;
    break;
  case IN:
    perfComm = new PerformAssemblerCommandIN;
    break;
  case IRET:
    perfComm = new PerformAssemblerCommandIRET;
    break;
  case JE:
    perfComm = new PerformAssemblerCommandJE;
    break;
  case JG:
    perfComm = new PerformAssemblerCommandJG;
    break;
  case JL:
    perfComm = new PerformAssemblerCommandJL;
    break;
  case JMP:
    perfComm = new PerformAssemblerCommandJMP;
    break;
  case LDA:
    perfComm = new PerformAssemblerCommandLDA;
    break;
  case LDX:
    perfComm = new PerformAssemblerCommandLDX;
    break;
  case LDSW:
    perfComm = new PerformAssemblerCommandLDSW;
    break;
  case OR:
    perfComm = new PerformAssemblerCommandOR;
    break;
  case OUT:
    perfComm = new PerformAssemblerCommandOUT;
    break;
  case SHL:
    perfComm = new PerformAssemblerCommandSHL;
    break;
  case STA:
    perfComm = new PerformAssemblerCommandSTA;
    break;
  case STSW:
    perfComm = new PerformAssemblerCommandSTSW;
    break;
  case STX:
    perfComm = new PerformAssemblerCommandSTX;
    break;
  case SUB:
    perfComm = new PerformAssemblerCommandSUB;
    break;
  }

  return perfComm;
}


int Compiler::getCommand(string line)
{
  int result = UNK;

  if (line == "ADD")
    result = ADD;
  else if (line == "AND")
    result = AND;
  else if (line == "CMP")
    result = CMP;
  else if (line == "HLT")
    result = HLT;
  else if (line == "IN")
    result = IN;
  else if (line == "IRET")
    result = IRET;
  else if (line == "JE")
    result = JE;
  else if (line == "JG")
    result = JG;
  else if (line == "JL")
    result = JL;
  else if (line == "JMP")
    result = JMP;
  else if (line == "LDA")
    result = LDA;
  else if (line == "LDX")
    result = LDX;
  else if (line == "LDSW")
    result = LDSW;
  else if (line == "OR")
    result = OR;
  else if (line == "OUT")
    result = OUT;
  else if (line == "SHL")
    result = SHL;
  else if (line == "STA")
    result = STA;
  else if (line == "STSW")
    result = STSW;
  else if (line == "STX")
    result = STX;
  else if (line == "SUB")
    result = SUB;

  return result;
}


vector<AssemblerLine*> Compiler::CompileProgram(string program)
{
  vector<AssemblerLine*> compiled_program;
  numErrors = 0;
  error = "";
  allErrors.clear();

  // devide program into lines
  string delimiterChars = "\r\n";
  vector<string> lines;
  StringUtils::split(lines, program, delimiterChars, false);
  vector<string> as_lines;
  
  for each (string s in lines)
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
          allErrors.push_back("Error: Secong line of program must be number of lines in program");
        numErrors++;
        return compiled_program;
      }
    }

    for (int i = 2; i < static_cast<int>(as_lines.size()); i++)
    {
      AssemblerLine *al = compileAssemblerLineWithLocation(as_lines[i]);

      if (al == NULL || al->getLineType() == ASSEMBER_UNKNOWN) // compilation error
      {
        char c_er[100];
        if (numErrors == 0)
          compiled_program.clear();
       
        sprintf_s(c_er,"Error, line '%s': %s \n", as_lines[i].c_str(), error.c_str());
        allErrors.push_back(c_er);
        numErrors++;
      }
      else
      {
        if (numErrors == 0)
          compiled_program.push_back(al);
      }
    } // for
  }
  else
  {
    allErrors.push_back("Error: Program must be have minimum 3 lines of code");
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


AssemblerLine* Compiler::compileAssemblerLineWithLocation(string line)
{
  AssemblerLine *compiled_line = NULL;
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
      if (compiled_line != NULL)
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


AssemblerLine* Compiler::compileAssemblerLineWithoutLocation(string line)
{
  vector<Operand> opers;
  AssemblerLine *compiled_line = NULL;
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

  return compiled_line;
}


AssemblerLine* Compiler::compileAssemblerLineWithThreeOpers(vector<Operand> &opers)
{
  AssemblerLine *compiled_line = NULL;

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
            AssemblerCommand *com_line = new AssemblerCommand(command,
              addressing, static_cast<size_t>(atoi(opers[2].opString.c_str())),
              getCommandPerformFunc(command));
            com_line->setCommandType(command);
            compiled_line = new AssemblerLine(0, com_line);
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
  return compiled_line;
}


AssemblerLine* Compiler::compileAssemblerLineWithTwoOpers(vector<Operand> &opers)
{
  AssemblerLine *compiled_line = NULL;

  if (opers[0].opType == OP_TYPE_COMMAND)
  {
    if (opers[0].opString != "HLT" && opers[0].opString != "IRET" && opers[0].opString != "SHL")
    {
      if (opers[1].opType == OP_TYPE_NUMBER_ADDRESS ||
        opers[1].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
      {
        int command = getCommand(opers[0].opString);
        AssemblerCommand *com_line = new AssemblerCommand(command,
          DIRECT_ADDRESSING, static_cast<size_t>(atoi(opers[1].opString.c_str())),
          getCommandPerformFunc(command));
        com_line->setCommandType(command);
        compiled_line = new AssemblerLine(0, com_line);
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


AssemblerLine* Compiler::compileAssemblerLineWithOneOper(vector<Operand> &opers)
{
  AssemblerLine *compiled_line = NULL;

  if (opers[0].opType == OP_TYPE_NUMBER ||
    opers[0].opType == OP_TYPE_NUMBER_ADDRESS ||
    opers[0].opType == OP_TYPE_NUMBER_ADDRESS_ADDRESSING)
  {
    AssemblerData *data_line = new AssemblerData(atoi(opers[0].opString.c_str()));
    compiled_line = new AssemblerLine( 0, data_line);
  }
  else if (opers[0].opType == OP_TYPE_COMMAND)
  {
    if (opers[0].opString == "HLT" || opers[0].opString == "IRET" || opers[0].opString == "SHL")
    {
      int command = getCommand(opers[0].opString);
      AssemblerCommand *com_line = new AssemblerCommand(command, DIRECT_ADDRESSING, 0, getCommandPerformFunc(command));
      com_line->setCommandType(command);
      compiled_line = new AssemblerLine(0, com_line);
    }
    else
      error = "Command has parameters";
  }
  else
    error = "Operand must be number or command that has no parameters";

  return compiled_line;
}


CompiledProgram* Compiler::getCompiledProgram(string program)
{
  CompiledProgram* comp_prog = new CompiledProgram();

  comp_prog->compiledProgram = CompileProgram(program);
  comp_prog->Errors = allErrors;
  comp_prog->numErrors = numErrors;
  comp_prog->numLines = numLines;
  comp_prog->startAddress = startAddress;

  return comp_prog;
}


Compiler::Compiler()
{
}


Compiler::~Compiler()
{
}

string Compiler::error;
int Compiler::startAddress;
int Compiler::numLines;
int Compiler::numErrors;
vector<string> Compiler::allErrors;
