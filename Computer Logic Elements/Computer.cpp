#include "Computer.h"



Computer::Computer()
{
  /* Registers */
  m_RegA = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "Register A", REG_A);
  
  m_RegMBR = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "Register MBR", REG_MBR);
  m_RegRES = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "Register RES", REG_RES);

  m_RegPC = new ComputerLogicBuffer(m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register PC", REG_PC);
  m_RegX = new ComputerLogicBuffer(m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register X", REG_X);
  m_RegMAR = new ComputerLogicBuffer(m_Notifier, REGISTER, ADDRESS_REG_SIZE, "Register MAR", REG_MAR);

  m_RegICODE = new ComputerLogicBuffer(m_Notifier, REGISTER, ICODE_REG_SIZE, "Register ICODE", REG_ICODE);
  m_RegSW = new ComputerLogicBuffer(m_Notifier, REGISTER, SW_REG_SIZE, "Register SW", REG_SW);
  m_RegINT = new ComputerLogicINTReg(m_Notifier, REGISTER, INT_REG_SIZE, "Register INT", REG_INT);
  m_RegIR = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "Register IR", REG_IR);

  /* Flags */
  m_RegE = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag E", REG_E);
  m_RegF = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag F", REG_F);
  m_RegM = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag M", REG_M);
  m_RegZ = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag Z", REG_Z);
  m_RegO = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag O", REG_O);
  m_RegC = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag C", REG_C);
  m_RegS = new ComputerLogicBuffer(m_Notifier, REGISTER, FLAG_REG_SIZE, "Flag S", REG_S);

  /* Buses */
  m_BusMEM_RW = new ComputerLogicBuffer(m_Notifier, BUS, FLAG_REG_SIZE, "Memory Bus RW", BUS_MEM_RW);
  m_BusMEM_Data = new ComputerLogicBuffer(m_Notifier, BUS, DATA_REG_SIZE, "Memory Bus Data", BUS_MEM_DATA);
  m_BusMEM_Add = new ComputerLogicBuffer(m_Notifier, BUS, ADDRESS_REG_SIZE, "Memory Bus Add", BUS_MEM_ADD);

  m_BusIO_RW = new ComputerLogicBuffer(m_Notifier, BUS, FLAG_REG_SIZE, "IO Bus RW", BUS_IO_RW);
  m_BusIO_Data = new ComputerLogicBuffer(m_Notifier, BUS, DATA_REG_SIZE, "IO Bus Data", BUS_IO_DATA);
  m_BusIO_Add = new ComputerLogicBuffer(m_Notifier, BUS, ADDRESS_REG_SIZE, "IO Bus Add", BUS_IO_ADD);

  /* Ports */
  m_Port0 = new ComputerLogicBuffer(m_Notifier, PORT, PORT_VALUE_SIZE, "Port 0", PORT0);
  m_Port1 = new ComputerLogicBuffer(m_Notifier, PORT, PORT_VALUE_SIZE, "Port 1", PORT1);
  m_Port2 = new ComputerLogicBuffer(m_Notifier, PORT, PORT_VALUE_SIZE, "Port 2", PORT2);
  m_Port3 = new ComputerLogicBuffer(m_Notifier, PORT, PORT_VALUE_SIZE, "Port 3", PORT3);

  /* ALU registers*/
  m_ALURegA = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register A", ALU_REG_A);

  m_ALURegMBR = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register MBR", ALU_REG_MBR);

  m_ALURegRes = new ComputerLogicBuffer(m_Notifier, REGISTER, DATA_REG_SIZE, "ALU Register Result", ALU_REG_RES);

  /* Memory */
  m_Memory = new ComputerLogicMemory(m_Notifier, MEMORY_SIZE, "Memory", MEMORY_ID);
}



void Computer::resetAll()
{
  m_RegA->clearValue();
  m_RegMBR->clearValue();
  m_RegRES->clearValue();
  m_RegPC->clearValue();
  m_RegX->clearValue();
  m_RegMAR->clearValue();
  m_RegICODE->clearValue();
  m_RegSW->clearValue();
  m_RegINT->clearValue();

  m_RegE->clearValue();
  m_RegF->clearValue();
  m_RegM->clearValue();
  m_RegZ->clearValue();
  m_RegO->clearValue();
  m_RegC->clearValue();
  m_RegS->clearValue();

  m_BusMEM_RW->clearValue();
  m_BusMEM_Data->clearValue();
  m_BusMEM_Add->clearValue();
  m_BusIO_RW->clearValue();
  m_BusIO_Data->clearValue();
  m_BusIO_Add->clearValue();

  m_Port0->clearValue();
  m_Port1->clearValue();
  m_Port2->clearValue();
  m_Port3->clearValue();

  m_Memory->clearMemory();

  m_ALURegA->clearValue();
  m_ALURegMBR->clearValue();
  m_ALURegRes->clearValue();
}


Computer::~Computer()
{
  /* Registers */
  delete m_RegA;
  delete m_RegMBR;
  delete m_RegRES;

  delete m_RegPC;
  delete m_RegX;
  delete m_RegMAR;

  delete m_RegICODE;
  delete m_RegSW;
  delete m_RegINT;

  /* Flags */
  delete m_RegE;
  delete m_RegF;
  delete m_RegM;
  delete m_RegZ;
  delete m_RegO;
  delete m_RegC;
  delete m_RegS;

  /* Buses */
  delete m_BusMEM_RW;
  delete m_BusMEM_Data;
  delete m_BusMEM_Add;

  delete m_BusIO_RW;
  delete m_BusIO_Data;
  delete m_BusIO_Add;

  /* Ports */
  delete m_Port0;
  delete m_Port1;
  delete m_Port2;
  delete m_Port3;

  /* Memory */
  delete m_Memory;

  /* ALU registers */
  delete m_ALURegA;
  delete m_ALURegMBR;
  delete m_ALURegRes;

}


Computer::Computer(Computer&)
{
}

Computer* Computer::m_Instance = 0;
