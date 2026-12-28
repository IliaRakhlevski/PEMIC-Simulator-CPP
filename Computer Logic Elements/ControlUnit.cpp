#include "ControlUnit.h"
#include "Computer.h"
#include "../ALU Operations/DataOperation.h"
#include <cmath>


ControlUnit::ControlUnit(Computer &_computer) : computer(_computer)
{
}


AssemblerCommand* ControlUnit::getCurrentCommand() const
{
  return dynamic_cast<AssemblerCommand*>(computer.m_RegIR.getValue());
}


void ControlUnit::SetCurrentOperString(string spaces, string main_string)
{
  computer.getNotifier().step(spaces + main_string);
}


// The observers learn about a transfer in this order: the text, where the
// value comes from and goes to, and then, from the element itself, the change
void ControlUnit::AnnounceTransfer(const string &text, const Elements &from, const ComputerLogicElement &to)
{
  SetCurrentOperString("        ", text);
  computer.getNotifier().transfer(from, to);
}


// copy the content of one element to another
void ControlUnit::CopyValue(const string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to)
{
  AnnounceTransfer(text, { &from }, to);
  to.setValue(from.getValue());
}


// set a number that is calculated from other elements, or from none
void ControlUnit::SetNumber(const string &text, const Elements &from, ComputerLogicBuffer &to, int number)
{
  AnnounceTransfer(text, from, to);
  AssemblerData data(number);
  to.setValue(&data);
}


void ControlUnit::SetPC(int val, const Elements &from)
{
  SetNumber("Set value " + to_string(val) + " to register PC", from, computer.m_RegPC, val);
}


void ControlUnit::SetE(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'E'", {}, computer.m_RegE, val);
}


void ControlUnit::SetF(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'F'", {}, computer.m_RegF, val);
}


void ControlUnit::SetZ(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'Z'", {}, computer.m_RegZ, val);
}


void ControlUnit::SetS(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'S'", {}, computer.m_RegS, val);
}


void ControlUnit::SetC(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'C'", {}, computer.m_RegC, val);
}


void ControlUnit::SetO(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'O'", {}, computer.m_RegO, val);
}


void ControlUnit::SetM(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'M'", {}, computer.m_RegM, val);
}


void ControlUnit::CheckAddress(int address)
{
  if (address < 0 || address >= MEMORY_SIZE)
    throw ProgramError("ERROR: Address " + to_string(address) + " is outside the memory (0 - " + to_string(MEMORY_SIZE - 1) + ")");
}


void ControlUnit::SetMAR()
{
  const AssemblerCommand *command = getCurrentCommand();
  int address = static_cast<int>(command->getAddressParam());

  if (command->getAddressingParam() == DIRECT_ADDRESSING)
  {
    SetNumber("Direct addressing mode: Set value IR[AD] = " + to_string(address) + " in register 'MAR'",
      { &computer.m_RegIR }, computer.m_RegMAR, address);
  }
  else
  {
    int x = ((AssemblerData *)computer.m_RegX.getValue())->getNumber();
    int mar_address = address + x;
    CheckAddress(mar_address);

    SetNumber("Indirect addressing mode: 'X' = " + to_string(x) + ", IR[AD] = " + to_string(address) +
      ", Set value " + to_string(x) + " + " + to_string(address) + " = " + to_string(mar_address) + " in register 'MAR'",
      { &computer.m_RegX, &computer.m_RegIR }, computer.m_RegMAR, mar_address);
  }
}


// set address (from MAR) in address  bus and read(1)/write(0) 
// flag in read/write bus
void ControlUnit::SetRWandAddressBus(int value)
{
  CopyValue("Copy value " + computer.m_RegMAR.getValueText() + " from register 'MAR' to memory address bus",
    computer.m_RegMAR, computer.m_BusMEM_Add);

  // set read '1' ('0' write) flag to read/write bus
  SetNumber(value == 1 ? "Set '1' (read) to memory read/write bus" : "Set '0' (write) to memory read/write bus",
    {}, computer.m_BusMEM_RW, value);
}


void ControlUnit::MoveCommandFromMemToIR()
{
  SetCurrentOperString("    ", "Copy assembly command from memory to register 'IR'");

  CopyValue("Copy value " + computer.m_RegPC.getValueText() + " from register 'PC' to register 'MAR'",
    computer.m_RegPC, computer.m_RegMAR);

  SetRWandAddressBus(1);

  // set command from memory to data bus
  int addr = ((AssemblerData *)computer.m_BusMEM_Add.getValue())->getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory.getCell(addr);
  CopyValue("Copy command '" + cell.getValueText() + "' from memory to memory data bus",
    cell, computer.m_BusMEM_Data);

  // set command from memory data bus to MBR
  CopyValue("Copy command '" + computer.m_BusMEM_Data.getValueText() + "' from memory data bus to register 'MBR'",
    computer.m_BusMEM_Data, computer.m_RegMBR);

  // increment PC value
  int pc_val = ((AssemblerData *)computer.m_RegPC.getValue())->getNumber();
  SetCurrentOperString("        ", "Increment value of register 'PC'");
  SetPC(++pc_val);

  // set command to IR
  CopyValue("Copy command '" + computer.m_RegMBR.getValueText() + "' from register 'MBR' to register 'IR'",
    computer.m_RegMBR, computer.m_RegIR);

  SetE(1);
  SetF(0);

  SetCurrentOperString("    ", "End of assembly command copy from memory to register 'IR'");
}


void ControlUnit::ExecuteAssemblyLine()
{
  AssemblerCommand *command = getCurrentCommand();
  command->PerformCommand(*this);

  SetE(0);
  if (((AssemblerData *)computer.m_RegM.getValue())->getNumber() == 1 ||
      computer.m_RegINT.isAllElementsFalse())   
    SetF(1);
  SetCurrentOperString("    ", "End of command execution");

  if (command->getAssemblerCommand() == IRET)
    SetCurrentOperString("", "End of interrupt");
}


void ControlUnit::Set256ToMAR()
{
  SetNumber("Set value 256 to register MAR", {}, computer.m_RegMAR, 256);
}


void ControlUnit::MoveDataFromMBRToMem()
{
  SetRWandAddressBus(0);

  CopyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to memory data bus",
    computer.m_RegMBR, computer.m_BusMEM_Data);

  int addr = ((AssemblerData *)computer.m_BusMEM_Add.getValue())->getNumber();
  AnnounceTransfer("Copy value " + computer.m_BusMEM_Data.getValueText() + " from memory data bus to memory",
    { &computer.m_BusMEM_Data }, computer.m_Memory.getCell(addr));

  AssemblerData data(((AssemblerData *)computer.m_BusMEM_Data.getValue())->getNumber());
  computer.m_Memory.setCellValue(addr, &data, ASSEMBER_DATA);
}


void ControlUnit::MoveDataFromMemToMBR()
{
  SetRWandAddressBus(1);

  // set command from memory to data bus
  int addr = ((AssemblerData *)computer.m_BusMEM_Add.getValue())->getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory.getCell(addr);

  if (cell.getValue()->getType() == ASSEMBER_COMMAND)
    throw ProgramError("ERROR: This line is command line and contains no data");

  CopyValue("Copy value " + cell.getValueText() + " from memory to memory data bus",
    cell, computer.m_BusMEM_Data);

  // set data from memory data bus to MBR
  CopyValue("Copy value " + computer.m_BusMEM_Data.getValueText() + " from memory data bus to register 'MBR'",
    computer.m_BusMEM_Data, computer.m_RegMBR);
}


void ControlUnit::PerformInt()
{
  // ICODE holds the lowest of the waiting interrupts
  computer.getNotifier().transfer({ &computer.m_RegINT }, computer.m_RegICODE);
  AssemblerData index(computer.m_RegINT.GetMinOneBit());
  computer.m_RegICODE.setValue(&index);

  SetCurrentOperString("    ", "Copy PC value in address 256 of main memory - saving next assembly line address");

  Set256ToMAR();

  CopyValue("Copy value " + computer.m_RegPC.getValueText() + " from register 'PC' to register 'MBR'",
    computer.m_RegPC, computer.m_RegMBR);

  MoveDataFromMBRToMem();

  SetM(1);

  computer.m_RegINT.setValue(((AssemblerData *)computer.m_RegICODE.getValue())->getNumber(), false);
  
  // Go to interrupt procedure
  SetCurrentOperString("    ", "Go to interrupt procedure");

  // Set value of ICODE (index of interrupt) in MAR 
  CopyValue("Copy value " + computer.m_RegICODE.getValueText() + " from register 'ICODE' to register 'MAR'",
    computer.m_RegICODE, computer.m_RegMAR);

  // move address of interrupt procedure 
  MoveDataFromMemToMBR();

  // move interrupt address from MBR to PC
  CopyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'PC'",
    computer.m_RegMBR, computer.m_RegPC);

  SetF(1);

  SetCurrentOperString("    ", "Performing of interrupt procedure");
}


void ControlUnit::MoveDataFromMBRToAluMBR()
{
  CopyValue("Copy value " + computer.m_RegMBR.getValueText() + " from 'MBR' to register 'ALU MBR' in ALU",
    computer.m_RegMBR, computer.m_ALURegMBR);
}


void ControlUnit::MoveDataFromAToAluA()
{
  CopyValue("Copy value " + computer.m_RegA.getValueText() + " from 'A' to register 'ALU A' in ALU",
    computer.m_RegA, computer.m_ALURegA);
}


void ControlUnit::MoveDataFromAluResToA()
{
  CopyValue("Copy value " + computer.m_ALURegRes.getValueText() + " from register 'ALU RES' to register 'A'",
    computer.m_ALURegRes, computer.m_RegA);
}


void ControlUnit::PerformALUCommand(AssemblerCommand &command, string mes)
{
	SetCurrentOperString("    ", mes);

	if (command.getAssemblerCommand() != SHL)
	{
		SetMAR();
		MoveDataFromMemToMBR();
		MoveDataFromMBRToAluMBR();
	}

	MoveDataFromAToAluA();

	PerformALUOperation(command);

	if (command.getAssemblerCommand() != CMP)
		MoveDataFromAluResToA();
	
}


void ControlUnit::PerformALUOperation(AssemblerCommand &command)
{
	// SHL has no operand in memory: MBR still holds the command itself
	int mbr = 0;
	if (command.getAssemblerCommand() != SHL)
		mbr = ((AssemblerData *)computer.m_RegMBR.getValue())->getNumber();

	DataOperation data_oper(mbr,
		((AssemblerData *)computer.m_RegA.getValue())->getNumber(),
		-(int)(pow(2, DATA_REG_SIZE) / 2), (int)(pow(2, DATA_REG_SIZE) / 2) - 1);

	if (command.getAssemblerCommand() == ADD)
	{
		data_oper.operationADD();
	}
	else if (command.getAssemblerCommand() == SUB)
	{
		data_oper.operationSUB();
	}
	else if (command.getAssemblerCommand() == AND)
	{
		data_oper.operationAND();
	}
	else if (command.getAssemblerCommand() == OR)
	{
		data_oper.operationOR();
	}
	else if (command.getAssemblerCommand() == CMP)
	{
		data_oper.operationCMP();
	}
	else if (command.getAssemblerCommand() == SHL)
	{
		data_oper.operationSHL();
	}

	data_oper.getResult().GetNumberFromBits();

	Elements operands = { &computer.m_ALURegA };
	if (command.getAssemblerCommand() != SHL)
		operands.push_back(&computer.m_ALURegMBR);

	SetNumber("Performing of '" + command.getCommandString() + "' command",
		operands, computer.m_ALURegRes, data_oper.getResult().GetNumber());

	SetS((int)data_oper.S);
	SetC((int)data_oper.C);
	SetZ((int)data_oper.Z);
	SetO((int)data_oper.O);
}
