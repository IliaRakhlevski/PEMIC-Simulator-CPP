#pragma once
#include "ComputerLogicMemory.h"
#include "ComputerLogicBuffer.h"
#include "ComputerLogicINTReg.h"
#include "../Utils.h"
#include "../Observer/Notifier.h"


#define MEMORY_SIZE       32768
#define DATA_REG_SIZE     24
#define ADDRESS_REG_SIZE  15
#define FLAG_REG_SIZE     1
#define PORT_VALUE_SIZE   8
#define INT_REG_SIZE      256
#define SW_REG_SIZE       5
#define ICODE_REG_SIZE    8


enum { REG_A, REG_MBR, REG_RES, REG_PC, REG_X, REG_MAR, REG_ICODE, REG_SW, REG_INT, REG_IR,
       REG_E, REG_F, REG_M, REG_Z, REG_O, REG_C, REG_S, 
       BUS_MEM_RW, BUS_MEM_DATA, BUS_MEM_ADD,
       BUS_IO_RW, BUS_IO_DATA, BUS_IO_ADD,
       PORT0, PORT1, PORT2, PORT3,
       MEMORY_ID,
	   ALU_REG_A, ALU_REG_MBR, ALU_REG_RES};

#define MEMORY_CELL_ID 100


class Computer
{
  Notifier m_Notifier;   // the observers of the whole machine

  Computer() = default;

public:

  Computer(const Computer&) = delete;
  Computer& operator=(const Computer&) = delete;

  /* computer logic element */
  // memory
  ComputerLogicMemory m_Memory{ m_Notifier, MEMORY_SIZE, "Memory", MEMORY_ID };

  // registers
  ComputerLogicBuffer m_RegA{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register A", REG_A };
  ComputerLogicBuffer m_RegMBR{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register MBR", REG_MBR };
  ComputerLogicBuffer m_RegPC{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register PC", REG_PC };
  ComputerLogicBuffer m_RegX{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register X", REG_X };
  ComputerLogicBuffer m_RegMAR{ m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register MAR", REG_MAR };
  ComputerLogicBuffer m_RegICODE{ m_Notifier, REGISTER, ICODE_REG_SIZE, "Register ICODE", REG_ICODE };
  ComputerLogicBuffer m_RegIR{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register IR", REG_IR };
  ComputerLogicBuffer m_RegE{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag E", REG_E };
  ComputerLogicBuffer m_RegF{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag F", REG_F };
  ComputerLogicBuffer m_RegM{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag M", REG_M };
  ComputerLogicBuffer m_RegZ{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag Z", REG_Z };
  ComputerLogicBuffer m_RegO{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag O", REG_O };
  ComputerLogicBuffer m_RegS{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag S", REG_S };
  ComputerLogicBuffer m_RegC{ m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag C", REG_C };
  ComputerLogicBuffer m_RegRES{ m_Notifier, REGISTER, DATA_REG_SIZE, "Register RES", REG_RES };
  ComputerLogicBuffer m_RegSW{ m_Notifier, REGISTER, SW_REG_SIZE, "Register SW", REG_SW };

  // INT register
  ComputerLogicINTReg m_RegINT{ m_Notifier, REGISTER, INT_REG_SIZE, "Register INT", REG_INT };

  // Busses to memory 
  ComputerLogicBuffer m_BusMEM_RW{ m_Notifier, BUS, FLAG_REG_SIZE, "Memory Bus RW", BUS_MEM_RW };
  ComputerLogicBuffer m_BusMEM_Data{ m_Notifier, BUS, DATA_REG_SIZE, "Memory Bus Data", BUS_MEM_DATA };
  ComputerLogicBuffer m_BusMEM_Add{ m_Notifier, BUS, ADDRESS_REG_SIZE, "Memory Bus Add", BUS_MEM_ADD };

  // Busses to I/O 
  ComputerLogicBuffer m_BusIO_RW{ m_Notifier, BUS, FLAG_REG_SIZE, "IO Bus RW", BUS_IO_RW };
  ComputerLogicBuffer m_BusIO_Data{ m_Notifier, BUS, DATA_REG_SIZE, "IO Bus Data", BUS_IO_DATA };
  ComputerLogicBuffer m_BusIO_Add{ m_Notifier, BUS, ADDRESS_REG_SIZE, "IO Bus Add", BUS_IO_ADD };

  // I/O ports
  ComputerLogicBuffer m_Port0{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 0", PORT0 };
  ComputerLogicBuffer m_Port1{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 1", PORT1 };
  ComputerLogicBuffer m_Port2{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 2", PORT2 };
  ComputerLogicBuffer m_Port3{ m_Notifier, PORT, PORT_VALUE_SIZE, "Port 3", PORT3 };

  // ALU registers
  ComputerLogicBuffer m_ALURegA{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register A", ALU_REG_A };
  ComputerLogicBuffer m_ALURegMBR{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register MBR", ALU_REG_MBR };
  ComputerLogicBuffer m_ALURegRes{ m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register Result", ALU_REG_RES };

  static Computer* instance()
  {
    static Computer computer;
    return &computer;
  }

  void resetAll();

  Notifier& getNotifier() { return m_Notifier; }

};

