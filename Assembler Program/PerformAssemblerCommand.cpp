#include "PerformAssemblerCommand.h"
#include "AssemblerLine.h"
#include "../ALU Operations/DataOperation.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Computer Logic Elements/ControlUnit.h"


void PerformAssemblerCommandHLT::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandIRET::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandSHL::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.PerformALUCommand(command, "Execute SHL command");
}

void PerformAssemblerCommandADD::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.PerformALUCommand(command, "Execute ADD command");
}

void PerformAssemblerCommandAND::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandCMP::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.PerformALUCommand(command, "Execute CMP command");
}

void PerformAssemblerCommandIN::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandJE::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.SetCurrentOperString("    ", "Execute JE command");

	if (((AssemblerData *)cpu.getComputer().m_RegZ.getValue())->getNumber() == 1)
	{
		string c;
		c = "Z = 1: Perform jump to address " + to_string(command.getAddressParam());
		cpu.SetCurrentOperString("        ", c);
		cpu.SetPC(static_cast<int>(command.getAddressParam()), { &cpu.getComputer().m_RegIR });
	}
	else
	{
		cpu.SetCurrentOperString("        ", "Z = 0: NOT perform jump");
	}
}


void PerformAssemblerCommandJG::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.SetCurrentOperString("    ", "Execute JG command");

	string c;

	if (((AssemblerData *)cpu.getComputer().m_RegO.getValue())->getNumber() == ((AssemblerData *)cpu.getComputer().m_RegS.getValue())->getNumber()
		&&
		((AssemblerData *)cpu.getComputer().m_RegZ.getValue())->getNumber() == 0)
	{
		c = "O = S and Z = 0: Perform jump to address " + to_string(command.getAddressParam());
		cpu.SetCurrentOperString("        ", c);
		cpu.SetPC(static_cast<int>(command.getAddressParam()), { &cpu.getComputer().m_RegIR });
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)cpu.getComputer().m_RegO.getValue())->getNumber() != ((AssemblerData *)cpu.getComputer().m_RegS.getValue())->getNumber())
		{
			cur_oper_string = "O is not equal to Z";
			flag = true;
		}
		if (((AssemblerData *)cpu.getComputer().m_RegZ.getValue())->getNumber() == 1)
		{
			if (flag)
				cur_oper_string += ", ";
			cur_oper_string += "Z = 1";
		}
		cur_oper_string += ": NOT perform jump";
		cpu.SetCurrentOperString("        ", cur_oper_string);
	}
}


void PerformAssemblerCommandJL::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.SetCurrentOperString("    ", "Execute JL command");	

	string c;

	if (((AssemblerData *)cpu.getComputer().m_RegO.getValue())->getNumber() != ((AssemblerData *)cpu.getComputer().m_RegS.getValue())->getNumber()
		&&
		((AssemblerData *)cpu.getComputer().m_RegZ.getValue())->getNumber() == 0)
	{		
		c = "O is not equal S and Z = 0: Perform jump to address " + to_string(command.getAddressParam());
		cpu.SetCurrentOperString("        ", c);
		cpu.SetPC(static_cast<int>(command.getAddressParam()), { &cpu.getComputer().m_RegIR });
	}
	else
	{
		string cur_oper_string = "";
		bool flag = false;
		if (((AssemblerData *)cpu.getComputer().m_RegO.getValue())->getNumber() == ((AssemblerData *)cpu.getComputer().m_RegS.getValue())->getNumber())
		{			
			cur_oper_string = "O is equal to Z";
			flag = true;
		}
		if (((AssemblerData *)cpu.getComputer().m_RegZ.getValue())->getNumber() == 1)
		{
			if (flag)
				cur_oper_string += ", ";
			cur_oper_string += "Z = 1";
		}
		cur_oper_string += ": NOT perform jump";
		cpu.SetCurrentOperString("        ", cur_oper_string);
	}

}


void PerformAssemblerCommandJMP::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.SetCurrentOperString("    ", "Execute JMP command");

	cpu.SetPC(static_cast<int>(command.getAddressParam()), { &cpu.getComputer().m_RegIR });
}

void PerformAssemblerCommandLDA::PerformCommand(ControlUnit &cpu, AssemblerCommand&)
{
	cpu.SetCurrentOperString("    ", "Execute LDA command");
	cpu.SetMAR();
	cpu.MoveDataFromMemToMBR();

	// copy value from MBR to A
	Computer &computer = cpu.getComputer();
	cpu.CopyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'A'",
		computer.m_RegMBR, computer.m_RegA);
}

void PerformAssemblerCommandLDX::PerformCommand(ControlUnit &cpu, AssemblerCommand&)
{
	cpu.SetCurrentOperString("    ", "Execute LDX command");
	cpu.SetMAR();
	cpu.MoveDataFromMemToMBR();

	// copy value (15 bits) from MBR to X	
	Data data(DATA_REG_SIZE, false);
	data.SetNumber((int)((AssemblerData *)cpu.getComputer().m_RegMBR.getValue())->getNumber());
	data.ClearBits(16, 23);
	data.GetNumberFromBits();
	int val = data.GetNumber();

	cpu.SetNumber("Copy value " + to_string(val) + " from register 'MBR' (first 15 bits) to register 'X'",
		{ &cpu.getComputer().m_RegMBR }, cpu.getComputer().m_RegX, val);
}

void PerformAssemblerCommandLDSW::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandOR::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandOUT::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandSTA::PerformCommand(ControlUnit &cpu, AssemblerCommand&)
{
	cpu.SetCurrentOperString("    ", "Execute STA command");

	cpu.SetMAR();

	Computer &computer = cpu.getComputer();
	cpu.CopyValue("Copy value " + computer.m_RegA.getValueText() + " from register 'A' to register 'MBR'",
		computer.m_RegA, computer.m_RegMBR);

	cpu.MoveDataFromMBRToMem();
}

void PerformAssemblerCommandSTSW::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandSTX::PerformCommand(ControlUnit&, AssemblerCommand&)
{
}

void PerformAssemblerCommandSUB::PerformCommand(ControlUnit &cpu, AssemblerCommand &command)
{
	cpu.PerformALUCommand(command, "Execute SUB command");
}