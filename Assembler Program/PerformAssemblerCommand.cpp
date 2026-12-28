#include "PerformAssemblerCommand.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Log.h"
#include <cmath>


CurrentOperationString PerformAssemblerCommand::currentOperString;
AssemblerCommand* PerformAssemblerCommand::currentCommand;


void PerformAssemblerCommand::SetCurrentOperString(string spaces, string main_string)
{
  currentOperString.setString(spaces + main_string);
  Log::writeToLog(spaces + main_string);
}


void PerformAssemblerCommand::SetPC(int val)
{
  string c;
  c = "Set value " + to_string(val) + " to register PC";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegPC->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetE(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'E'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegE->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetF(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'F'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegF->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetZ(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'Z'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegZ->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetS(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'S'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegS->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetC(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'C'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegC->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetO(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'O'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegO->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetM(int val)
{
  string c;
  c = "Set value " + to_string(val) + " in register 'M'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegM->setValue(new AssemblerData(val));
}


void PerformAssemblerCommand::SetMAR()
{
  size_t mar_address;

  if (((AssemblerCommand*)currentCommand)->getAddressingParam() == DIRECT_ADDRESSING)
  {
    mar_address = ((AssemblerCommand*)currentCommand)->getAddressParam();
    string c;
    c = "Direct addressing mode: Set value IR[AD] = " + to_string(mar_address) + " in register 'MAR'";
    SetCurrentOperString("        ", c);
  }
  else
  {
	AssemblerData *data = (AssemblerData *)(Computer::instance()->m_RegX->getValue(false));
    mar_address = ((AssemblerCommand*)currentCommand)->getAddressParam() + (size_t)data->getNumber();

    string c;
    c = "Indirect addressing mode: 'X' = " + to_string(data->getNumber()) + ", IR[AD] = " + to_string(((AssemblerCommand*)currentCommand)->getAddressParam()) + ", Set value " + to_string(data->getNumber()) + " + " + to_string(((AssemblerCommand*)currentCommand)->getAddressParam()) + " = " + to_string(mar_address) + " in register 'MAR'";

    SetCurrentOperString("        ", c);
  }

  Computer::instance()->m_RegMAR->setValue(new AssemblerData(mar_address));
}


// set address (from MAR) in address  bus and read(1)/write(0) 
// flag in read/write bus
void PerformAssemblerCommand::SetRWandAddressBus(int value)
{
  // set address to address bus
  string c;
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegMAR->getValue(false))->getNumber()) + " from register 'MAR' to memory address bus";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_BusMEM_Add->setValue(Computer::instance()->m_RegMAR->getValue());


  // set read '1' ('0' write) flag to read/write bus
  if (value == 1)
    SetCurrentOperString("        ", "Set '1' (read) to memory read/write bus");
  else
    SetCurrentOperString("        ", "Set '0' (write) to memory read/write bus");

  Computer::instance()->m_BusMEM_RW->setValue(new AssemblerData(value));

}


void PerformAssemblerCommand::MoveCommandFromMemToIR()
{
  SetCurrentOperString("    ", "Copy assembly command from memory to register 'IR'");

  // copy value from PC to MAR
  string c;
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegPC->getValue(false))->getNumber()) + " from register 'PC' to register 'MAR'";
  SetCurrentOperString("        ", c);

  Computer::instance()->m_RegMAR->setValue(Computer::instance()->m_RegPC->getValue());

  SetRWandAddressBus(1);

  // set command from memory to data bus
  int addr = (int)((AssemblerData *)Computer::instance()->m_BusMEM_Add->getValue(false))->getNumber();
  AssemblerCommand* ass_com =  (AssemblerCommand*)(Computer::instance()->m_Memory->getCellValue(addr));
  c = "Copy command '" + ass_com->getCommandString() + "' from memory to memory data bus";
  SetCurrentOperString("        ", c);

  Computer::instance()->m_BusMEM_Data->setValue(ass_com);


  // set command from memory data bus to MBR
  c = "Copy command '" + Computer::instance()->m_BusMEM_Data->getValue(false)->getCommandString() + "' from memory data bus to register 'MBR'";
  SetCurrentOperString("        ", c);

  Computer::instance()->m_RegMBR->setValue(Computer::instance()->m_BusMEM_Data->getValue());

  // increment PC value
  int pc_val = ((AssemblerData *)Computer::instance()->m_RegPC->getValue(false))->getNumber();
  SetCurrentOperString("        ", "Increment value of register 'PC'");
  SetPC(++pc_val);

  // set command to IR
  c = "Copy command '" + Computer::instance()->m_RegMBR->getValue(false)->getCommandString() + "' from register 'MBR' to register 'IR'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegIR->setValue(Computer::instance()->m_RegMBR->getValue());

  SetE(1);
  SetF(0);

  SetCurrentOperString("    ", "End of assembly command copy from memory to register 'IR'");
}


void PerformAssemblerCommand::ExecuteAssemblyLine()
{
  currentCommand->PerformCommand();

  SetE(0);
  if (((AssemblerData *)Computer::instance()->m_RegM->getValue(false))->getNumber() == 1 ||
      Computer::instance()->m_RegINT->isAllElementsFalse())   
  SetF(1);
  SetCurrentOperString("    ", "End of command execution");

  if (currentCommand->getCommandType() == IRET)
    SetCurrentOperString("", "End of interrupt");
}


void PerformAssemblerCommand::Set256ToMAR()
{
  SetCurrentOperString("        ", "Set value 256 to register MAR");
  Computer::instance()->m_RegMAR->setValue(new AssemblerData(256));
}


void PerformAssemblerCommand::MoveDataFromMBRToMem()
{
  SetRWandAddressBus(0);

  // set command from MBR to data bus
  int addr = (int)((AssemblerData *)Computer::instance()->m_BusMEM_Add->getValue(false))->getNumber();
  string c;
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber()) + " from register 'MBR' to memory data bus";
  SetCurrentOperString("        ", c);

  Computer::instance()->m_BusMEM_Data->setValue(Computer::instance()->m_RegMBR->getValue());

  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_BusMEM_Data->getValue(false))->getNumber()) + " from memory data bus to memory";
  SetCurrentOperString("        ", c);

  Computer::instance()->m_Memory->setCellValue(addr, (Assembler*)new AssemblerData(((AssemblerData *)Computer::instance()->m_BusMEM_Data->getValue())->getNumber()), ASSEMBER_DATA);

  //c = to_string(((AssemblerData *)Computer::instance()->m_BusMEM_Data->getValue(false))->getNumber()); 
  //Computer::instance()->m_Memory->getCellValue(addr, false)->setCommandString(c);

}


void PerformAssemblerCommand::MoveDataFromMemToMBR()
{
	SetRWandAddressBus(1);

	// set command from memory to data bus
	int addr = (int)((AssemblerData *)Computer::instance()->m_BusMEM_Add->getValue(false))->getNumber();

	Assembler *ass_line = Computer::instance()->m_Memory->getCellValue(addr);

	if (ass_line == nullptr)
	{
		SetCurrentOperString("", "ERROR: Empty assembly line");
		return;
		// STOP RUNNING
	}
	else if (ass_line->getType() == ASSEMBER_COMMAND)
	{
		SetCurrentOperString("", "ERROR: This line is command line and contains no data");
		return;
		// STOP RUNNING
	}

	string c;
	c = "Copy value " + to_string(((AssemblerData*)ass_line)->getNumber()) + " from memory to memory data bus";
	SetCurrentOperString("        ", c);
	Computer::instance()->m_BusMEM_Data->setValue(ass_line->getValue());

	// set data from memory data bus to MBR
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_BusMEM_Data->getValue(false))->getNumber()) + " from memory data bus to register 'MBR'";
	SetCurrentOperString("        ", c);
	
	Computer::instance()->m_RegMBR->setValue(Computer::instance()->m_BusMEM_Data->getValue());
}


void PerformAssemblerCommand::PerformInt()
{
  SetCurrentOperString("    ", "Copy PC value in address 256 of main memory - saving next assembly line address");

  Set256ToMAR();

  string c;
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegPC->getValue(false))->getNumber()) + " from register 'PC' to register 'MBR'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegMBR->setValue(Computer::instance()->m_RegPC->getValue());

  MoveDataFromMBRToMem();

  SetM(1);

  Computer::instance()->m_RegINT->setValue(((AssemblerData *)Computer::instance()->m_RegICODE->getValue())->getNumber(), false);
  
  // Go to interrupt procedure
  SetCurrentOperString("    ", "Go to interrupt procedure");

  // Set value of ICODE (index of interrupt) in MAR 
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegICODE->getValue(false))->getNumber()) + " from register 'ICODE' to register 'MAR'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegMAR->setValue(Computer::instance()->m_RegICODE->getValue());

  // move address of interrupt procedure 
  MoveDataFromMemToMBR();

  // move interrupt address from MBR to PC
  c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber()) + " from register 'MBR' to register 'PC'";
  SetCurrentOperString("        ", c);
  Computer::instance()->m_RegPC->setValue(Computer::instance()->m_RegMBR->getValue());

  SetF(1);

  SetCurrentOperString("    ", "Performing of interrupt procedure");
}


void PerformAssemblerCommand::MoveDataFromMBRToAluMBR()
{
	string c;
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber()) + " from 'MBR' to register 'ALU MBR' in ALU";
	SetCurrentOperString("        ", c);

	Computer::instance()->m_ALURegMBR->setValue(Computer::instance()->m_RegMBR->getValue());
	
}


void PerformAssemblerCommand::MoveDataFromAToAluA()
{
	string c;
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegA->getValue(false))->getNumber()) + " from 'A' to register 'ALU A' in ALU";
	SetCurrentOperString("        ", c);

	Computer::instance()->m_ALURegA->setValue(Computer::instance()->m_RegA->getValue());
}


void PerformAssemblerCommand::MoveDataFromAluResToA()
{
	string c;
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_ALURegRes->getValue(false))->getNumber()) + " from register 'ALU RES' to register 'A'";
	SetCurrentOperString("        ", c);

	Computer::instance()->m_RegA->setValue(Computer::instance()->m_ALURegRes->getValue());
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
	string c;
	c = "Performing of '" + command->getCommandString() + "' command";
	SetCurrentOperString("        ", c);

	PerformALUOperation(command);

	if (command->getAssemblerCommand() != CMP)
		MoveDataFromAluResToA();
	
}


void PerformAssemblerCommand::PerformALUOperation(AssemblerCommand *command)
{
	// SHL has no operand in memory: MBR still holds the command itself
	int mbr = 0;
	if (command->getAssemblerCommand() != SHL)
		mbr = ((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber();

	DataOperation *data_oper = new DataOperation(mbr,
		((AssemblerData *)Computer::instance()->m_RegA->getValue(false))->getNumber(),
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

	Computer::instance()->m_ALURegRes->setValue(new AssemblerData(data_oper->getResult()->GetNumber()));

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

	if (((AssemblerData *)Computer::instance()->m_RegZ->getValue(false))->getNumber() == 1)
	{
		string c;
		c = "Z = 1: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(currentCommand->getAddressParam());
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

	if (((AssemblerData *)Computer::instance()->m_RegO->getValue(false))->getNumber() == ((AssemblerData *)Computer::instance()->m_RegS->getValue(false))->getNumber()
		&&
		((AssemblerData *)Computer::instance()->m_RegZ->getValue(false))->getNumber() == 0)
	{
		c = "O = S and Z = 0: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(currentCommand->getAddressParam());
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)Computer::instance()->m_RegO->getValue(false))->getNumber() != ((AssemblerData *)Computer::instance()->m_RegS->getValue(false))->getNumber())
		{
			cur_oper_string = "O is not equal to Z";
			flag = true;
		}
		if (((AssemblerData *)Computer::instance()->m_RegZ->getValue(false))->getNumber() == 1)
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

	if (((AssemblerData *)Computer::instance()->m_RegO->getValue(false))->getNumber() != ((AssemblerData *)Computer::instance()->m_RegS->getValue(false))->getNumber()
		&&
		((AssemblerData *)Computer::instance()->m_RegZ->getValue(false))->getNumber() == 0)
	{		
		c = "O is not equal S and Z = 0: Perform jump to address " + to_string(currentCommand->getAddressParam());
		SetCurrentOperString("        ", c);
		SetPC(currentCommand->getAddressParam());
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)Computer::instance()->m_RegO->getValue(false))->getNumber() == ((AssemblerData *)Computer::instance()->m_RegS->getValue(false))->getNumber())
		{			
			cur_oper_string = "O is equal to Z";
			flag = true;
		}
		if (((AssemblerData *)Computer::instance()->m_RegZ->getValue(false))->getNumber() == 1)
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

	SetPC(currentCommand->getAddressParam());
}

void PerformAssemblerCommandLDA::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute LDA command");
	SetMAR();
	MoveDataFromMemToMBR();

	// copy value from MBR to A
	string c;
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber()) + " from register 'MBR' to register 'A'";
	SetCurrentOperString("        ", c);
	Computer::instance()->m_RegA->setValue(Computer::instance()->m_RegMBR->getValue());
}

void PerformAssemblerCommandLDX::PerformCommand(AssemblerCommand *command)
{
	SetCurrentOperString("    ", "Execute LDX command");
	SetMAR();
	MoveDataFromMemToMBR();

	// copy value (15 bits) from MBR to X	
	Data *data = new Data(DATA_REG_SIZE, false);
	data->SetNumber((int)((AssemblerData *)Computer::instance()->m_RegMBR->getValue(false))->getNumber());
	data->ClearBits(16, 23);
	data->GetNumberFromBits();
	int val = data->GetNumber();

	string c;
	c = "Copy value " + to_string(val) + " from register 'MBR' (first 15 bits) to register 'X'";
	SetCurrentOperString("        ", c);
	Computer::instance()->m_RegX->setValue(new AssemblerData(val));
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

	string c;
	c = "Copy value " + to_string(((AssemblerData *)Computer::instance()->m_RegA->getValue(false))->getNumber()) + " from register 'A' to register 'MBR'";
	SetCurrentOperString("        ", c);
	Computer::instance()->m_RegMBR->setValue(Computer::instance()->m_RegA->getValue());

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