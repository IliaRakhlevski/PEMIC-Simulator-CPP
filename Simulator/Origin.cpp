#include "Origin.h"
#include "../Assembler Program/InstructionTable.h"
#include <map>


namespace
{
  bool isJump(Opcode opcode)
  {
    return opcode == Opcode::JMP || opcode == Opcode::JE || opcode == Opcode::JG || opcode == Opcode::JL;
  }


  std::string getCommandName(const Origin &origin)
  {
    const std::string text = InstructionTable::getText(origin.command);
    return text.substr(0, text.find(' '));
  }


  std::string explainCalculation(const Origin &origin)
  {
    const std::string a = origin.from.at(0).value;
    if (origin.command.getOpcode() == Opcode::SHL)
      return "The ALU moved all the bits of " + a + " one place to the left.";

    const std::string b = origin.from.at(1).value;
    switch (origin.command.getOpcode())
    {
      case Opcode::ADD: return "The ALU added " + a + " and " + b + ".";
      case Opcode::SUB: return "The ALU subtracted " + b + " from " + a + ".";
      case Opcode::CMP: return "The ALU compared " + a + " with " + b + ": it subtracted " + b + " from " + a + ".";
      default:          return "The ALU did " + getCommandName(origin) + " with the bits of " + a + " and " + b + ".";
    }
  }


  // Z, S, C and O after a calculation
  std::string explainFlag(const std::string &flag, bool isSet, const Origin &origin)
  {
    const std::string command = getCommandName(origin);
    const std::string result = "The result of " + command + " is " + origin.from.at(0).value;

    if (flag == "Flag Z")
      return result + (isSet ? "." : ", not 0.");
    if (flag == "Flag S")
      return result + (isSet ? ", a negative number." : ", not a negative number.");

    const Opcode opcode = origin.command.getOpcode();
    if (opcode == Opcode::AND || opcode == Opcode::OR)
      return command + " always puts 0 here.";
    if (flag == "Flag O")
      return isSet ? "The exact result of " + command + " does not fit into 24 bits." :
                     "The exact result of " + command + " fits into 24 bits.";

    // C
    if (opcode == Opcode::SHL)
      return std::string("The bit that left the register on the left was ") + (isSet ? "1." : "0.");
    if (opcode == Opcode::ADD)
      return isSet ? "The addition had a carry out of the highest bit." : "The addition had no carry out of the highest bit.";
    return isSet ? "The subtraction had to borrow for the highest bit." : "The subtraction did not have to borrow for the highest bit.";
  }


  // A value that is not taken from another element
  std::string explainConstant(const std::string &element, bool isOne, const Origin &origin)
  {
    if (element == "Register PC")
      return "The command was taken from the memory, so PC grew by 1. Now it shows the next command.";
    if (element == "Register MAR")
      return "Cell 256 keeps the address to return to after an interrupt.";
    if (element == "Register INT")
      return "The CPU has accepted an interrupt, so this interrupt does not wait any more.";
    if (element == "Flag E")
      return isOne ? "The command is in IR. Now it is performed." : "The command is over.";
    if (element == "Flag M")
      return isOne ? "An interrupt procedure begins. Other interrupts must wait." : "IRET ends the interrupt procedure.";
    if (element == "Flag F")
    {
      if (!isOne)
        return "The command is fetched.";
      return origin.cycle == Cycle::INTERRUPT ? "The address of the interrupt procedure is in PC. Next, its first command is fetched." :
                                                "The command is over. Next, a new one is fetched.";
    }
    if (element == "Memory Bus RW")
      return isOne ? "1 means: read from the memory." : "0 means: write to the memory.";
    if (element == "IO Bus RW")
      return isOne ? "1 means: read from a port." : "0 means: write to a port.";
    return "The CPU has set it.";
  }


  std::string explainMovement(const std::string &element, const std::string &value, const Origin &origin)
  {
    if (origin.from.empty())
      return explainConstant(element, value == "1", origin);

    const SourceValue &source = origin.from.front();
    if (element == "ALU Register Result")
      return explainCalculation(origin);
    if (source.name == "ALU Register Result" && element != "Register A")
      return explainFlag(element, value == "1", origin);
    if (source.name == "Register SW" && element != "Register MBR")
      return "LDSW has loaded SW, and this flag is one of its bits.";
    if (element == "Register SW" && origin.from.size() > 1)
      return "SW is made of the flags M, Z, O, C and S.";
    if (element == "Register ICODE")
      return "It is the lowest number of the interrupts that wait.";

    const std::string command = InstructionTable::getText(origin.command);
    if (element == "Register MAR" && source.name == "Register X")
      return "X and the address in the command " + command + " together: " + source.value + " + " +
             std::to_string(origin.command.getAddress()) + ".";
    if (element == "Register MAR" && source.name == "Register IR")
      return "It is the address in the command " + command + ".";
    if (element == "Register PC" && isJump(origin.command.getOpcode()))
      return "The jump " + command + " has put its address here.";

    std::string reason = "It came from " + getReadableName(source.name) + ".";
    if (source.value != value)
      reason += " There it was " + source.value + ", but only the lowest bits are taken.";
    if (element == "Register PC")
      reason += origin.cycle == Cycle::INTERRUPT ? " It is the address of the interrupt procedure." :
                                                   " It is the address to return to after the interrupt.";
    return reason;
  }


  std::string getMoment(const Origin &origin)
  {
    const std::string tick = "tick " + std::to_string(origin.tick);
    const std::string cell = "cell " + std::to_string(origin.commandAddress);
    switch (origin.cycle)
    {
      case Cycle::FETCH:   return "When: the command from " + cell + " was fetched, " + tick + ".";
      case Cycle::EXECUTE: return "When: " + InstructionTable::getText(origin.command) + " from " + cell + " was performed, " + tick + ".";
      default:             return "When: an interrupt began, " + tick + ".";
    }
  }
}


std::string getReadableName(const std::string &element)
{
  static const std::map<std::string, std::string> names =
  {
    { "ALU Register A",      "A in the ALU" },
    { "ALU Register MBR",    "MBR in the ALU" },
    { "ALU Register Result", "Result in the ALU" },
    { "Memory Bus RW",       "the read/write bus of the memory" },
    { "Memory Bus Add",      "the address bus of the memory" },
    { "Memory Bus Data",     "the data bus of the memory" },
    { "IO Bus RW",           "the read/write bus of the ports" },
    { "IO Bus Add",          "the address bus of the ports" },
    { "IO Bus Data",         "the data bus of the ports" }
  };
  if (const auto found = names.find(element); found != names.end())
    return found->second;

  const std::string cell = "MemoryCell_";
  if (element.compare(0, cell.size(), cell) == 0)
    return "cell " + element.substr(cell.size());

  std::string name = element;   // "Register A", "Flag Z", "Port 0"
  if (!name.empty() && name.front() >= 'A' && name.front() <= 'Z')
    name.front() = static_cast<char>(name.front() - 'A' + 'a');
  return name;
}


std::string explain(const std::string &element, const std::string &value, const Origin &origin)
{
  switch (origin.kind)
  {
    case OriginKind::NOBODY:
      return value.empty() ? "Nobody has written to this cell." : "Nothing has come here since the program was loaded.";
    case OriginKind::PROGRAM:
      return "It is a line of the program.";
    case OriginKind::HAND:
      return "You changed it by hand.";
    case OriginKind::START:
      return element == "Register PC" ? "The program begins at this address." : "Every run begins with fetching a command.";
    default:
      return explainMovement(element, value, origin) + "\n" + getMoment(origin);
  }
}
