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
  static Computer *m_Instance;

  Notifier m_Notifier;   // the observers of the whole machine

  Computer();
  Computer(Computer&);
  ~Computer();

public:

  /* computer logic element */
  // memory
  ComputerLogicMemory *m_Memory;

  // registers
  ComputerLogicBuffer *m_RegA, *m_RegMBR, *m_RegPC, *m_RegX, *m_RegMAR, *m_RegICODE, *m_RegIR,
    *m_RegE, *m_RegF, *m_RegM, *m_RegZ, *m_RegO, *m_RegS, *m_RegC,
    *m_RegRES, *m_RegSW;

  // INT register
  ComputerLogicINTReg *m_RegINT;

  // Busses to memory 
  ComputerLogicBuffer *m_BusMEM_RW, *m_BusMEM_Data, *m_BusMEM_Add;

  // Busses to I/O 
  ComputerLogicBuffer *m_BusIO_RW, *m_BusIO_Data, *m_BusIO_Add;

  // I/O ports
  ComputerLogicBuffer *m_Port0, *m_Port1, *m_Port2, *m_Port3;

  // ALU registers
  ComputerLogicBuffer *m_ALURegA, *m_ALURegMBR, *m_ALURegRes;

  static Computer* instance()
  {
    if (!m_Instance)
      m_Instance = new Computer;
    return m_Instance;
  }

  void resetAll();

  Notifier& getNotifier() { return m_Notifier; }

};

