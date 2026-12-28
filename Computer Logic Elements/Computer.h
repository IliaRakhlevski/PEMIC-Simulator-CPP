#pragma once
#include "ComputerLogicMemory.h"
#include "ComputerLogicBuffer.h"
#include "ComputerLogicINTReg.h"
#include "../Observer/Notifier.h"


#define MEMORY_SIZE       32768
#define DATA_REG_SIZE     24
#define ADDRESS_REG_SIZE  15
#define FLAG_REG_SIZE     1
#define PORT_VALUE_SIZE   8
#define INT_REG_SIZE      256
#define SW_REG_SIZE       5
#define ICODE_REG_SIZE    8


class Computer
{
  Notifier m_Notifier;   // the observers of the whole machine

public:

  Computer() = default;
  Computer(const Computer&) = delete;
  Computer& operator=(const Computer&) = delete;

  /* computer logic element */
  // memory
  ComputerLogicMemory m_Memory{ m_Notifier, MEMORY_SIZE, "Memory" };

  // registers
  ComputerLogicBuffer m_RegA{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register A" };
  ComputerLogicBuffer m_RegMBR{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register MBR" };
  ComputerLogicBuffer m_RegPC{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register PC" };
  ComputerLogicBuffer m_RegX{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register X" };
  ComputerLogicBuffer m_RegMAR{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register MAR" };
  ComputerLogicBuffer m_RegICODE{ m_Notifier, REGISTER, ICODE_REG_SIZE, "Register ICODE" };
  ComputerLogicBuffer m_RegIR{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register IR" };
  ComputerLogicBuffer m_RegE{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag E" };
  ComputerLogicBuffer m_RegF{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag F" };
  ComputerLogicBuffer m_RegM{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag M" };
  ComputerLogicBuffer m_RegZ{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag Z" };
  ComputerLogicBuffer m_RegO{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag O" };
  ComputerLogicBuffer m_RegS{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag S" };
  ComputerLogicBuffer m_RegC{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag C" };
  ComputerLogicBuffer m_RegRES{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register RES" };
  ComputerLogicBuffer m_RegSW{ m_Notifier, REGISTER, SW_REG_SIZE, "Register SW" };

  // INT register
  ComputerLogicINTReg m_RegINT{ m_Notifier, REGISTER, INT_REG_SIZE, "Register INT" };

  // Busses to memory 
  ComputerLogicBuffer m_BusMEM_RW{ m_Notifier, BUS, FLAG_REG_SIZE, "Memory Bus RW" };
  ComputerLogicBuffer m_BusMEM_Data{ m_Notifier, BUS, DATA_REG_SIZE, "Memory Bus Data" };
  ComputerLogicBuffer m_BusMEM_Add{ m_Notifier, BUS, ADDRESS_REG_SIZE, "Memory Bus Add" };

  // Busses to I/O 
  ComputerLogicBuffer m_BusIO_RW{ m_Notifier, BUS, FLAG_REG_SIZE, "IO Bus RW" };
  ComputerLogicBuffer m_BusIO_Data{ m_Notifier, BUS, DATA_REG_SIZE, "IO Bus Data" };
  ComputerLogicBuffer m_BusIO_Add{ m_Notifier, BUS, ADDRESS_REG_SIZE, "IO Bus Add" };

  // I/O ports
  ComputerLogicBuffer m_Port0{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 0" };
  ComputerLogicBuffer m_Port1{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 1" };
  ComputerLogicBuffer m_Port2{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 2" };
  ComputerLogicBuffer m_Port3{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 3" };

  // ALU registers
  ComputerLogicBuffer m_ALURegA{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register A" };
  ComputerLogicBuffer m_ALURegMBR{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register MBR" };
  ComputerLogicBuffer m_ALURegRes{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register Result" };

  void resetAll();

  Notifier& getNotifier() { return m_Notifier; }

};

