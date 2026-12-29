#include "ControlUnit.h"
#include "Computer.h"
#include "../ALU Operations/DataOperation.h"
#include "../Assembler Program/InstructionTable.h"
#include "../Assembler Program/PerformAssemblerCommand.h"


ControlUnit::ControlUnit(Computer &usedComputer) : computer(usedComputer)
{
}


void ControlUnit::reset()
{
  state = State();
  setE(0);
  setF(1);
}


Cycle ControlUnit::getCycle() const
{
  if (computer.m_RegE.getNumber() == 1)
    return Cycle::EXECUTE;
  return computer.m_RegF.getNumber() == 1 ? Cycle::FETCH : Cycle::INTERRUPT;
}


void ControlUnit::tick()
{
  if (state.halted)
    return;

  switch (getCycle())
  {
    case Cycle::FETCH:     fetch(state.counter);     break;
    case Cycle::EXECUTE:   execute(state.counter);   break;
    case Cycle::INTERRUPT: interrupt(state.counter); break;
  }

  state.tickCount++;
  if (!state.halted)
    state.counter = (state.counter + 1) % 4;   // two bits: 0 comes after 3
}


const Word& ControlUnit::getCurrentCommand() const
{
  const Word &command = computer.m_RegIR.getValue();
  if (!command.isCommand())
    throw std::logic_error("There is no command in IR");
  return command;
}


void ControlUnit::setCurrentOperString(const std::string &spaces, const std::string &text)
{
  computer.getNotifier().step(spaces + text);
}


// The observers learn about a transfer in this order: the text, where the
// value comes from and goes to, and then, from the element itself, the change
void ControlUnit::announceTransfer(const std::string &text, const Elements &from, const ComputerLogicElement &to)
{
  setCurrentOperString("        ", text);
  computer.getNotifier().transfer(from, to);
}


// copy the content of one element to another
void ControlUnit::copyValue(const std::string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to)
{
  announceTransfer(text, { &from }, to);
  to.setValue(from.getValue());
}


// set a number that is calculated from other elements, or from none
void ControlUnit::setNumber(const std::string &text, const Elements &from, ComputerLogicBuffer &to, int number)
{
  announceTransfer(text, from, to);
  to.setValue(Word::fromNumber(number));
}


void ControlUnit::setNumber(const Elements &from, ComputerLogicBuffer &to, int number)
{
  computer.getNotifier().transfer(from, to);
  to.setValue(Word::fromNumber(number));
}


void ControlUnit::setPC(int value, const Elements &from)
{
  setNumber("Set value " + std::to_string(value) + " to register PC", from, computer.m_RegPC, value);
}


void ControlUnit::setE(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'E'", {}, computer.m_RegE, value);
}


void ControlUnit::setF(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'F'", {}, computer.m_RegF, value);
}


// Z, S, C and O tell about the last result of the ALU
void ControlUnit::setZ(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'Z'", { &computer.m_ALURegRes }, computer.m_RegZ, value);
}


void ControlUnit::setS(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'S'", { &computer.m_ALURegRes }, computer.m_RegS, value);
}


void ControlUnit::setC(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'C'", { &computer.m_ALURegRes }, computer.m_RegC, value);
}


void ControlUnit::setO(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'O'", { &computer.m_ALURegRes }, computer.m_RegO, value);
}


void ControlUnit::setM(int value)
{
  setNumber("Set value " + std::to_string(value) + " in register 'M'", {}, computer.m_RegM, value);
}


void ControlUnit::checkAddress(int address)
{
  if (address < 0 || address >= MEMORY_SIZE)
    throw ProgramError("ERROR: Address " + std::to_string(address) + " is outside the memory (0 - " + std::to_string(MEMORY_SIZE - 1) + ")");
}


void ControlUnit::checkPort(int number)
{
  if (number < 0 || number >= PORT_COUNT)
    throw ProgramError("ERROR: There is no port " + std::to_string(number) + " (0 - " + std::to_string(PORT_COUNT - 1) + ")");
}


void ControlUnit::setMAR()
{
  const Word &command = getCurrentCommand();
  const int address = command.getAddress();

  if (!command.isIndexed())
  {
    setNumber("Direct addressing mode: Set value IR[AD] = " + std::to_string(address) + " in register 'MAR'",
      { &computer.m_RegIR }, computer.m_RegMAR, address);
  }
  else
  {
    const int x = computer.m_RegX.getNumber();
    const int marAddress = address + x;
    checkAddress(marAddress);

    setNumber("Indirect addressing mode: 'X' = " + std::to_string(x) + ", IR[AD] = " + std::to_string(address) +
      ", Set value " + std::to_string(x) + " + " + std::to_string(address) + " = " + std::to_string(marAddress) + " in register 'MAR'",
      { &computer.m_RegX, &computer.m_RegIR }, computer.m_RegMAR, marAddress);
  }
}


// Put the address from MAR on an address bus and 1 (read) or 0 (write)
// on its read-write bus. 'name' says which buses they are.
void ControlUnit::setBuses(const std::string &name, ComputerLogicBuffer &addressBus, ComputerLogicBuffer &rwBus, int value)
{
  copyValue("Copy value " + computer.m_RegMAR.getValueText() + " from register 'MAR' to " + name + " address bus",
    computer.m_RegMAR, addressBus);

  setNumber(std::string(value == 1 ? "Set '1' (read) to " : "Set '0' (write) to ") + name + " read/write bus",
    {}, rwBus, value);
}


void ControlUnit::setRWandAddressBus(int value)
{
  setBuses("memory", computer.m_BusMEM_Add, computer.m_BusMEM_RW, value);
}


void ControlUnit::setRWandAddressBusIO(int value)
{
  setBuses("I/O", computer.m_BusIO_Add, computer.m_BusIO_RW, value);
}


void ControlUnit::fetch(int time)
{
  switch (time)
  {
    case 0:
      setCurrentOperString("    ", "Copy assembly command from memory to register 'IR'");
      copyValue("Copy value " + computer.m_RegPC.getValueText() + " from register 'PC' to register 'MAR'",
        computer.m_RegPC, computer.m_RegMAR);
      break;

    case 1:
      moveCommandFromMemToMBR();
      setCurrentOperString("        ", "Increment value of register 'PC'");
      setPC(computer.m_RegPC.getNumber() + 1);
      break;

    case 2:
      copyValue("Copy command '" + computer.m_RegMBR.getValueText() + "' from register 'MBR' to register 'IR'",
        computer.m_RegMBR, computer.m_RegIR);
      break;

    case 3:
      setE(1);
      setF(0);
      setCurrentOperString("    ", "End of assembly command copy from memory to register 'IR'");
      break;
  }
}


void ControlUnit::execute(int time)
{
  const Word command = getCurrentCommand();
  const PerformAssemblerCommand &performer = PerformAssemblerCommand::get(command.getOpcode());

  switch (time)
  {
    case 0:
      setCurrentOperString("    ", std::string("Execute ") + InstructionTable::findByOpcode(command.getOpcode())->name + " command");
      performer.t0(*this, command);
      break;

    case 1:
      performer.t1(*this, command);
      break;

    case 2:
      performer.t2(*this, command);
      break;

    case 3:   // the same for all commands
      setE(0);
      if (computer.m_RegM.getNumber() == 1 ||
          computer.m_RegINT.isAllElementsFalse())
        setF(1);
      setCurrentOperString("    ", "End of command execution");

      if (command.getOpcode() == Opcode::IRET)
        setCurrentOperString("", "End of interrupt");
      break;
  }
}


void ControlUnit::interrupt(int time)
{
  switch (time)
  {
    case 0:
      // ICODE holds the lowest of the waiting interrupts
      setNumber({ &computer.m_RegINT }, computer.m_RegICODE, computer.m_RegINT.getMinOneBit());

      setCurrentOperString("    ", "Copy PC value in address 256 of main memory - saving next assembly line address");
      set256ToMAR();
      copyValue("Copy value " + computer.m_RegPC.getValueText() + " from register 'PC' to register 'MBR'",
        computer.m_RegPC, computer.m_RegMBR);
      break;

    case 1:
      moveDataFromMBRToMem();
      setM(1);

      // the interrupt no longer waits
      computer.getNotifier().transfer({}, computer.m_RegINT);
      computer.m_RegINT.setValue(computer.m_RegICODE.getNumber(), false);
      break;

    case 2:
      // the cell with the number of the interrupt holds the address of its procedure
      setCurrentOperString("    ", "Go to interrupt procedure");
      copyValue("Copy value " + computer.m_RegICODE.getValueText() + " from register 'ICODE' to register 'MAR'",
        computer.m_RegICODE, computer.m_RegMAR);
      moveDataFromMemToMBR();
      break;

    case 3:
      copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'PC'",
        computer.m_RegMBR, computer.m_RegPC);
      setF(1);
      setCurrentOperString("    ", "Performing of interrupt procedure");
      break;
  }
}


void ControlUnit::set256ToMAR()
{
  setNumber("Set value 256 to register MAR", {}, computer.m_RegMAR, 256);
}


void ControlUnit::moveDataFromMBRToMem()
{
  setRWandAddressBus(0);

  copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to memory data bus",
    computer.m_RegMBR, computer.m_BusMEM_Data);

  const int address = computer.m_BusMEM_Add.getNumber();
  announceTransfer("Copy value " + computer.m_BusMEM_Data.getValueText() + " from memory data bus to memory",
    { &computer.m_BusMEM_Data }, computer.m_Memory.getCell(address));

  computer.m_Memory.setCellValue(address, computer.m_BusMEM_Data.getValue());
}


void ControlUnit::moveCommandFromMemToMBR()
{
  setRWandAddressBus(1);

  const int address = computer.m_BusMEM_Add.getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory.getCell(address);
  copyValue("Copy command '" + cell.getValueText() + "' from memory to memory data bus",
    cell, computer.m_BusMEM_Data);

  copyValue("Copy command '" + computer.m_BusMEM_Data.getValueText() + "' from memory data bus to register 'MBR'",
    computer.m_BusMEM_Data, computer.m_RegMBR);
}


void ControlUnit::moveDataFromMemToMBR()
{
  setRWandAddressBus(1);

  // set command from memory to data bus
  const int address = computer.m_BusMEM_Add.getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory.getCell(address);

  if (cell.getValue().isEmpty())
    throw ProgramError("ERROR: Empty assembly line");
  if (cell.getValue().isCommand())
    throw ProgramError("ERROR: This line is command line and contains no data");

  copyValue("Copy value " + cell.getValueText() + " from memory to memory data bus",
    cell, computer.m_BusMEM_Data);

  // set data from memory data bus to MBR
  copyValue("Copy value " + computer.m_BusMEM_Data.getValueText() + " from memory data bus to register 'MBR'",
    computer.m_BusMEM_Data, computer.m_RegMBR);
}


void ControlUnit::moveDataFromIOToMBR()
{
  setRWandAddressBusIO(1);

  const int number = computer.m_BusIO_Add.getNumber();
  checkPort(number);
  const ComputerLogicBuffer &port = computer.getPort(number);
  copyValue("Copy value " + port.getValueText() + " (first 8 bits) from port " + std::to_string(number) + " to I/O data bus",
    port, computer.m_BusIO_Data);

  copyValue("Copy value " + computer.m_BusIO_Data.getValueText() + " (first 8 bits) from I/O data bus to register 'MBR'",
    computer.m_BusIO_Data, computer.m_RegMBR);
}


void ControlUnit::moveDataFromMBRToIO()
{
  setRWandAddressBusIO(0);

  copyValue("Copy value " + computer.m_RegMBR.getValueText() + " (first 8 bits) from register 'MBR' to I/O data bus",
    computer.m_RegMBR, computer.m_BusIO_Data);

  const int number = computer.m_BusIO_Add.getNumber();
  checkPort(number);
  copyValue("Copy value " + computer.m_BusIO_Data.getValueText() + " from I/O data bus to port " + std::to_string(number),
    computer.m_BusIO_Data, computer.getPort(number));
}


void ControlUnit::moveDataFromMBRToAluMBR()
{
  copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from 'MBR' to register 'ALU MBR' in ALU",
    computer.m_RegMBR, computer.m_ALURegMBR);
}


void ControlUnit::moveDataFromAToAluA()
{
  copyValue("Copy value " + computer.m_RegA.getValueText() + " from 'A' to register 'ALU A' in ALU",
    computer.m_RegA, computer.m_ALURegA);
}


void ControlUnit::moveDataFromAluResToA()
{
  copyValue("Copy value " + computer.m_ALURegRes.getValueText() + " from register 'ALU RES' to register 'A'",
    computer.m_ALURegRes, computer.m_RegA);
}


// SHL has no operand in memory; for the others it is already in MBR
void ControlUnit::performALUCommand(const Word &command)
{
  if (command.getOpcode() != Opcode::SHL)
    moveDataFromMBRToAluMBR();

  moveDataFromAToAluA();

  performALUOperation(command);

  if (command.getOpcode() != Opcode::CMP)
    moveDataFromAluResToA();
}


void ControlUnit::performALUOperation(const Word &command)
{
  // SHL has no operand in memory: MBR still holds the command itself
  const bool hasOperand = command.getOpcode() != Opcode::SHL;
  const int mbr = hasOperand ? computer.m_RegMBR.getNumber() : 0;

  DataOperation operation(mbr, computer.m_RegA.getNumber());

  switch (command.getOpcode())
  {
    case Opcode::ADD: operation.operationADD(); break;
    case Opcode::SUB: operation.operationSUB(); break;
    case Opcode::AND: operation.operationAND(); break;
    case Opcode::OR:  operation.operationOR();  break;
    case Opcode::CMP: operation.operationCMP(); break;
    case Opcode::SHL: operation.operationSHL(); break;
    default: throw std::logic_error("'" + InstructionTable::getText(command) + "' is not an ALU command");
  }

  Elements operands = { &computer.m_ALURegA };
  if (hasOperand)
    operands.push_back(&computer.m_ALURegMBR);

  setNumber("Performing of '" + InstructionTable::getText(command) + "' command",
    operands, computer.m_ALURegRes, operation.getResult());

  setS(operation.S);
  setC(operation.C);
  setZ(operation.Z);
  setO(operation.O);
}
