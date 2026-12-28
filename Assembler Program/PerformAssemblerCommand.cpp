#include "PerformAssemblerCommand.h"
#include "../Computer Logic Elements/Computer.h"
#include <cmath>


AssemblerCommand* PerformAssemblerCommand::currentCommand;


void PerformAssemblerCommand::SetCurrentOperString(string spaces, string main_string)
{
  Computer::instance()->getNotifier().step(spaces + main_string);
}


// The observers learn about a transfer in this order: the text, where the
// value comes from and goes to, and then, from the element itself, the change
void PerformAssemblerCommand::AnnounceTransfer(const string &text, const Elements &from, const ComputerLogicElement &to)
{
  SetCurrentOperString("        ", text);
  Computer::instance()->getNotifier().transfer(from, to);
}


// copy the content of one element to another
void PerformAssemblerCommand::CopyValue(const string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to)
{
  AnnounceTransfer(text, { &from }, to);
  to.setValue(from.getValue());
}


// set a number that is calculated from other elements, or from none
void PerformAssemblerCommand::SetNumber(const string &text, const Elements &from, ComputerLogicBuffer &to, int number)
{
  AnnounceTransfer(text, from, to);
  AssemblerData data(number);
  to.setValue(&data);
}


void PerformAssemblerCommand::SetPC(int val, const Elements &from)
{
  SetNumber("Set value " + to_string(val) + " to register PC", from, *Computer::instance()->m_RegPC, val);
}


void PerformAssemblerCommand::SetE(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'E'", {}, *Computer::instance()->m_RegE, val);
}


void PerformAssemblerCommand::SetF(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'F'", {}, *Computer::instance()->m_RegF, val);
}


void PerformAssemblerCommand::SetZ(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'Z'", {}, *Computer::instance()->m_RegZ, val);
}


void PerformAssemblerCommand::SetS(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'S'", {}, *Computer::instance()->m_RegS, val);
}


void PerformAssemblerCommand::SetC(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'C'", {}, *Computer::instance()->m_RegC, val);
}


void PerformAssemblerCommand::SetO(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'O'", {}, *Computer::instance()->m_RegO, val);
}


void PerformAssemblerCommand::SetM(int val)
{
  SetNumber("Set value " + to_string(val) + " in register 'M'", {}, *Computer::instance()->m_RegM, val);
}


void PerformAssemblerCommand::SetMAR()
{
  Computer &computer = *Computer::instance();
  int address = static_cast<int>(currentCommand->getAddressParam());

  if (currentCommand->getAddressingParam() == DIRECT_ADDRESSING)
  {
    SetNumber("Direct addressing mode: Set value IR[AD] = " + to_string(address) + " in register 'MAR'",
      { computer.m_RegIR }, *computer.m_RegMAR, address);
  }
  else
  {
    int x = ((AssemblerData *)computer.m_RegX->getValue())->getNumber();
    int mar_address = address + x;

    SetNumber("Indirect addressing mode: 'X' = " + to_string(x) + ", IR[AD] = " + to_string(address) +
      ", Set value " + to_string(x) + " + " + to_string(address) + " = " + to_string(mar_address) + " in register 'MAR'",
      { computer.m_RegX, computer.m_RegIR }, *computer.m_RegMAR, mar_address);
  }
}


// set address (from MAR) in address  bus and read(1)/write(0) 
// flag in read/write bus
void PerformAssemblerCommand::SetRWandAddressBus(int value)
{
  Computer &computer = *Computer::instance();

  CopyValue("Copy value " + computer.m_RegMAR->getValueText() + " from register 'MAR' to memory address bus",
    *computer.m_RegMAR, *computer.m_BusMEM_Add);

  // set read '1' ('0' write) flag to read/write bus
  SetNumber(value == 1 ? "Set '1' (read) to memory read/write bus" : "Set '0' (write) to memory read/write bus",
    {}, *computer.m_BusMEM_RW, value);
}


void PerformAssemblerCommand::MoveCommandFromMemToIR()
{
  Computer &computer = *Computer::instance();

  SetCurrentOperString("    ", "Copy assembly command from memory to register 'IR'");

  CopyValue("Copy value " + computer.m_RegPC->getValueText() + " from register 'PC' to register 'MAR'",
    *computer.m_RegPC, *computer.m_RegMAR);

  SetRWandAddressBus(1);

  // set command from memory to data bus
  int addr = ((AssemblerData *)computer.m_BusMEM_Add->getValue())->getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory->getCell(addr);
  CopyValue("Copy command '" + cell.getValueText() + "' from memory to memory data bus",
    cell, *computer.m_BusMEM_Data);

  // set command from memory data bus to MBR
  CopyValue("Copy command '" + computer.m_BusMEM_Data->getValueText() + "' from memory data bus to register 'MBR'",
    *computer.m_BusMEM_Data, *computer.m_RegMBR);

  // increment PC value
  int pc_val = ((AssemblerData *)computer.m_RegPC->getValue())->getNumber();
  SetCurrentOperString("        ", "Increment value of register 'PC'");
  SetPC(++pc_val);

  // set command to IR
  CopyValue("Copy command '" + computer.m_RegMBR->getValueText() + "' from register 'MBR' to register 'IR'",
    *computer.m_RegMBR, *computer.m_RegIR);

  SetE(1);
  SetF(0);

  SetCurrentOperString("    ", "End of assembly command copy from memory to register 'IR'");
}


void PerformAssemblerCommand::ExecuteAssemblyLine()
{
  currentCommand->PerformCommand();

  SetE(0);
  if (((AssemblerData *)Computer::instance()->m_RegM->getValue())->getNumber() == 1 ||
      Computer::instance()->m_RegINT->isAllElementsFalse())   
  SetF(1);
  SetCurrentOperString("    ", "End of command execution");

  if (currentCommand->getCommandType() == IRET)
    SetCurrentOperString("", "End of interrupt");
}


void PerformAssemblerCommand::Set256ToMAR()
{
  SetNumber("Set value 256 to register MAR", {}, *Computer::instance()->m_RegMAR, 256);
}


void PerformAssemblerCommand::MoveDataFromMBRToMem()
{
  Computer &computer = *Computer::instance();

  SetRWandAddressBus(0);

  CopyValue("Copy value " + computer.m_RegMBR->getValueText() + " from register 'MBR' to memory data bus",
    *computer.m_RegMBR, *computer.m_BusMEM_Data);

  int addr = ((AssemblerData *)computer.m_BusMEM_Add->getValue())->getNumber();
  AnnounceTransfer("Copy value " + computer.m_BusMEM_Data->getValueText() + " from memory data bus to memory",
    { computer.m_BusMEM_Data }, computer.m_Memory->getCell(addr));

  AssemblerData data(((AssemblerData *)computer.m_BusMEM_Data->getValue())->getNumber());
  computer.m_Memory->setCellValue(addr, &data, ASSEMBER_DATA);
}


void PerformAssemblerCommand::MoveDataFromMemToMBR()
{
  Computer &computer = *Computer::instance();

  SetRWandAddressBus(1);

  // set command from memory to data bus
  int addr = ((AssemblerData *)computer.m_BusMEM_Add->getValue())->getNumber();
  const ComputerLogicBuffer &cell = computer.m_Memory->getCell(addr);

  if (cell.getValue()->getType() == ASSEMBER_COMMAND)
  {
    SetCurrentOperString("", "ERROR: This line is command line and contains no data");
    return;
    // STOP RUNNING
  }

  CopyValue("Copy value " + cell.getValueText() + " from memory to memory data bus",
    cell, *computer.m_BusMEM_Data);

  // set data from memory data bus to MBR
  CopyValue("Copy value " + computer.m_BusMEM_Data->getValueText() + " from memory data bus to register 'MBR'",
    *computer.m_BusMEM_Data, *computer.m_RegMBR);
}


void PerformAssemblerCommand::PerformInt()
{
  Computer &computer = *Computer::instance();

  SetCurrentOperString("    ", "Copy PC value in address 256 of main memory - saving next assembly line address");

  Set256ToMAR();

  CopyValue("Copy value " + computer.m_RegPC->getValueText() + " from register 'PC' to register 'MBR'",
    *computer.m_RegPC, *computer.m_RegMBR);

  MoveDataFromMBRToMem();

  SetM(1);

  computer.m_RegINT->setValue(((AssemblerData *)computer.m_RegICODE->getValue())->getNumber(), false);
  
  // Go to interrupt procedure
  SetCurrentOperString("    ", "Go to interrupt procedure");

  // Set value of ICODE (index of interrupt) in MAR 
  CopyValue("Copy value " + computer.m_RegICODE->getValueText() + " from register 'ICODE' to register 'MAR'",
    *computer.m_RegICODE, *computer.m_RegMAR);

  // move address of interrupt procedure 
  MoveDataFromMemToMBR();

  // move interrupt address from MBR to PC
  CopyValue("Copy value " + computer.m_RegMBR->getValueText() + " from register 'MBR' to register 'PC'",
    *computer.m_RegMBR, *computer.m_RegPC);

  SetF(1);

  SetCurrentOperString("    ", "Performing of interrupt procedure");
}


void PerformAssemblerCommand::MoveDataFromMBRToAluMBR()
{
  Computer &computer = *Computer::instance();
  CopyValue("Copy value " + computer.m_RegMBR->getValueText() + " from 'MBR' to register 'ALU MBR' in ALU",
    *computer.m_RegMBR, *computer.m_ALURegMBR);
}


void PerformAssemblerCommand::MoveDataFromAToAluA()
{
  Computer &computer = *Computer::instance();
  CopyValue("Copy value " + computer.m_RegA->getValueText() + " from 'A' to register 'ALU A' in ALU",
    *computer.m_RegA, *computer.m_ALURegA);
}


void PerformAssemblerCommand::MoveDataFromAluResToA()
{
  Computer &computer = *Computer::instance();
  CopyValue("Copy value " + computer.m_ALURegRes->getValueText() + " from register 'ALU RES' to register 'A'",
    *computer.m_ALURegRes, *computer.m_RegA);
}


void PerformAssemblerCommand::PerformALUCommand(AssemblerCommand *command, string mes)
{
	SetCurrentOperString("    ", mes);

	if (command->getAssemblerCommand() != SHL)
	{
		SetMAR();
		MoveDataFromMemToMBR();
		MoveDataFromMBRToAluMBR();
	}

	MoveDataFromAToAluA();

	PerformALUOperation(command);

	if (command->getAssemblerCommand() != CMP)
		MoveDataFromAluResToA();
	
}


void PerformAssemblerCommand::PerformALUOperation(AssemblerCommand *command)
{
	// SHL has no operand in memory: MBR still holds the command itself
	int mbr = 0;
	if (command->getAssemblerCommand() != SHL)
		mbr = ((AssemblerData *)Computer::instance()->m_RegMBR->getValue())->getNumber();

	DataOperation *data_oper = new DataOperation(mbr,
		((AssemblerData *)Computer::instance()->m_RegA->getValue())->getNumber(),
		-(int)(pow(2, DATA_REG_SIZE) / 2), (int)(pow(2, DATA_REG_SIZE) / 2) - 1);

	if (command->getAssemblerCommand() == ADD)
	{
		data_oper->operationADD();
	}
	else if (command->getAssemblerCommand() == SUB)
	{
		data_oper->operationSUB();
	}
	else if (command->getAssemblerCommand() == AND)
	{
		data_oper->operationAND();
	}
	else if (command->getAssemblerCommand() == OR)
	{
		data_oper->operationOR();
	}
	else if (command->getAssemblerCommand() == CMP)
	{
		data_oper->operationCMP();
	}
	else if (command->getAssemblerCommand() == SHL)
	{
		data_oper->operationSHL();
	}

	data_oper->getResult()->GetNumberFromBits();

	Computer &computer = *Computer::instance();
	Elements operands = { computer.m_ALURegA };
	if (command->getAssemblerCommand() != SHL)
		operands.push_back(computer.m_ALURegMBR);

	SetNumber("Performing of '" + command->getCommandString() + "' command",
		operands, *computer.m_ALURegRes, data_oper->getResult()->GetNumber());

	SetS((int)data_oper->S);
	SetC((int)data_oper->C);
	SetZ((int)data_oper->Z);
	SetO((int)data_oper->O);
}



PerformAssemblerCommand::PerformAssemblerCommand()
{
}

void PerformAssemblerCommand::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandHLT::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandIRET::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandSHL::PerformCommand(AssemblerCommand *command)
{
	PerformALUCommand(command, "Execute SHL command");
}

void PerformAssemblerCommandADD::PerformCommand(AssemblerCommand *command)
{
	PerformALUCommand(command, "Execute ADD command");
}

void PerformAssemblerCommandAND::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandCMP::PerformCommand(AssemblerCommand *command)
{
	PerformALUCommand(command, "Execute CMP command");
}

void PerformAssemblerCommandIN::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandJE::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute JE command");

	if (((AssemblerData *)Computer::instance()->m_RegZ->getValue())->getNumber() == 1)
	{
		string c;
		c = "Z = 1: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(static_cast<int>(currentCommand->getAddressParam()), { Computer::instance()->m_RegIR });
	}
	else
	{
		SetCurrentOperString("        ", "Z = 0: NOT perform jump");
	}
}


void PerformAssemblerCommandJG::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute JG command");

	string c;

	if (((AssemblerData *)Computer::instance()->m_RegO->getValue())->getNumber() == ((AssemblerData *)Computer::instance()->m_RegS->getValue())->getNumber()
		&&
		((AssemblerData *)Computer::instance()->m_RegZ->getValue())->getNumber() == 0)
	{
		c = "O = S and Z = 0: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(static_cast<int>(currentCommand->getAddressParam()), { Computer::instance()->m_RegIR });
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)Computer::instance()->m_RegO->getValue())->getNumber() != ((AssemblerData *)Computer::instance()->m_RegS->getValue())->getNumber())
		{
			cur_oper_string = "O is not equal to Z";
			flag = true;
		}
		if (((AssemblerData *)Computer::instance()->m_RegZ->getValue())->getNumber() == 1)
		{
			if (flag)
				cur_oper_string += ", ";
			cur_oper_string += "Z = 1";
		}
		cur_oper_string += ": NOT perform jump";
		SetCurrentOperString("        ", cur_oper_string);
	}
}


void PerformAssemblerCommandJL::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute JL command");	

	string c;

	if (((AssemblerData *)Computer::instance()->m_RegO->getValue())->getNumber() != ((AssemblerData *)Computer::instance()->m_RegS->getValue())->getNumber()
		&&
		((AssemblerData *)Computer::instance()->m_RegZ->getValue())->getNumber() == 0)
	{		
		c = "O is not equal S and Z = 0: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(static_cast<int>(currentCommand->getAddressParam()), { Computer::instance()->m_RegIR });
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)Computer::instance()->m_RegO->getValue())->getNumber() == ((AssemblerData *)Computer::instance()->m_RegS->getValue())->getNumber())
		{			
			cur_oper_string = "O is equal to Z";
			flag = true;
		}
		if (((AssemblerData *)Computer::instance()->m_RegZ->getValue())->getNumber() == 1)
		{
			if (flag)
				cur_oper_string += ", ";
			cur_oper_string += "Z = 1";
		}
		cur_oper_string += ": NOT perform jump";
		SetCurrentOperString("        ", cur_oper_string);
	}

}


void PerformAssemblerCommandJMP::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute JMP command");

	SetPC(static_cast<int>(currentCommand->getAddressParam()), { Computer::instance()->m_RegIR });
}

void PerformAssemblerCommandLDA::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute LDA command");
	SetMAR();
	MoveDataFromMemToMBR();

	// copy value from MBR to A
	Computer &computer = *Computer::instance();
	CopyValue("Copy value " + computer.m_RegMBR->getValueText() + " from register 'MBR' to register 'A'",
		*computer.m_RegMBR, *computer.m_RegA);
}

void PerformAssemblerCommandLDX::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute LDX command");
	SetMAR();
	MoveDataFromMemToMBR();

	// copy value (15 bits) from MBR to X	
	Data *data = new Data(DATA_REG_SIZE, false);
	data->SetNumber((int)((AssemblerData *)Computer::instance()->m_RegMBR->getValue())->getNumber());
	data->ClearBits(16, 23);
	data->GetNumberFromBits();
	int val = data->GetNumber();

	SetNumber("Copy value " + to_string(val) + " from register 'MBR' (first 15 bits) to register 'X'",
		{ Computer::instance()->m_RegMBR }, *Computer::instance()->m_RegX, val);
}

void PerformAssemblerCommandLDSW::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandOR::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandOUT::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandSTA::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute STA command");

	SetMAR();

	Computer &computer = *Computer::instance();
	CopyValue("Copy value " + computer.m_RegA->getValueText() + " from register 'A' to register 'MBR'",
		*computer.m_RegA, *computer.m_RegMBR);

	MoveDataFromMBRToMem();
}

void PerformAssemblerCommandSTSW::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandSTX::PerformCommand(AssemblerCommand *command)
{
}

void PerformAssemblerCommandSUB::PerformCommand(AssemblerCommand *command)
{
	PerformALUCommand(command, "Execute SUB command");
}