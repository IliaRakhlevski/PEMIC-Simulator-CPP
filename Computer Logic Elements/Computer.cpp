#include "Computer.h"



Computer::Computer()
{
  /* Registers */
  m_RegA = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "Register A", REG_A);
  m_RegA->registerObserver(NotificationsDispatcher::instance());
  
  m_RegMBR = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "Register MBR", REG_MBR);
  m_RegMBR->registerObserver(NotificationsDispatcher::instance());
  m_RegRES = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "Register RES", REG_RES);
  m_RegRES->registerObserver(NotificationsDispatcher::instance());

  m_RegPC = new ComputerLogicBuffer(REGISTER, ADDRESS_REG_SIZE, "Register PC", REG_PC);
  m_RegPC->registerObserver(NotificationsDispatcher::instance());
  m_RegX = new ComputerLogicBuffer(REGISTER, ADDRESS_REG_SIZE, "Register X", REG_X);
  m_RegX->registerObserver(NotificationsDispatcher::instance());
  m_RegMAR = new ComputerLogicBuffer(REGISTER, ADDRESS_REG_SIZE, "Register MAR", REG_MAR);
  m_RegMAR->registerObserver(NotificationsDispatcher::instance());

  m_RegICODE = new ComputerLogicBuffer(REGISTER, ICODE_REG_SIZE, "Register ICODE", REG_ICODE);
  m_RegICODE->registerObserver(NotificationsDispatcher::instance());
  m_RegSW = new ComputerLogicBuffer(REGISTER, SW_REG_SIZE, "Register SW", REG_SW);
  m_RegSW->registerObserver(NotificationsDispatcher::instance());
  m_RegINT = new ComputerLogicINTReg(REGISTER, INT_REG_SIZE, "Register INT", REG_INT);
  m_RegINT->registerObserver(NotificationsDispatcher::instance());
  m_RegIR = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "Register IR", REG_IR);
  m_RegIR->registerObserver(NotificationsDispatcher::instance());

  /* Flags */
  m_RegE = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag E", REG_E);
  m_RegE->registerObserver(NotificationsDispatcher::instance());
  m_RegF = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag F", REG_F);
  m_RegF->registerObserver(NotificationsDispatcher::instance());
  m_RegM = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag M", REG_M);
  m_RegM->registerObserver(NotificationsDispatcher::instance());
  m_RegZ = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag Z", REG_Z);
  m_RegZ->registerObserver(NotificationsDispatcher::instance());
  m_RegO = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag O", REG_O);
  m_RegO->registerObserver(NotificationsDispatcher::instance());
  m_RegC = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag C", REG_C);
  m_RegC->registerObserver(NotificationsDispatcher::instance());
  m_RegS = new ComputerLogicBuffer(REGISTER, FLAG_REG_SIZE, "Flag S", REG_S);
  m_RegS->registerObserver(NotificationsDispatcher::instance());

  /* Buses */
  m_BusMEM_RW = new ComputerLogicBuffer(BUS, FLAG_REG_SIZE, "Memory Bus RW", BUS_MEM_RW);
  m_BusMEM_RW->registerObserver(NotificationsDispatcher::instance());
  m_BusMEM_Data = new ComputerLogicBuffer(BUS, DATA_REG_SIZE, "Memory Bus Data", BUS_MEM_DATA);
  m_BusMEM_Data->registerObserver(NotificationsDispatcher::instance());
  m_BusMEM_Add = new ComputerLogicBuffer(BUS, ADDRESS_REG_SIZE, "Memory Bus Add", BUS_MEM_ADD);
  m_BusMEM_Add->registerObserver(NotificationsDispatcher::instance());

  m_BusIO_RW = new ComputerLogicBuffer(BUS, FLAG_REG_SIZE, "IO Bus RW", BUS_IO_RW);
  m_BusIO_RW->registerObserver(NotificationsDispatcher::instance());
  m_BusIO_Data = new ComputerLogicBuffer(BUS, DATA_REG_SIZE, "IO Bus Data", BUS_IO_DATA);
  m_BusIO_Data->registerObserver(NotificationsDispatcher::instance());
  m_BusIO_Add = new ComputerLogicBuffer(BUS, ADDRESS_REG_SIZE, "IO Bus Add", BUS_IO_ADD);
  m_BusIO_Add->registerObserver(NotificationsDispatcher::instance());

  /* Ports */
  m_Port0 = new ComputerLogicBuffer(PORT, PORT_VALUE_SIZE, "Port 0", PORT0);
  m_Port0->registerObserver(NotificationsDispatcher::instance());
  m_Port1 = new ComputerLogicBuffer(PORT, PORT_VALUE_SIZE, "Port 1", PORT1);
  m_Port1->registerObserver(NotificationsDispatcher::instance());
  m_Port2 = new ComputerLogicBuffer(PORT, PORT_VALUE_SIZE, "Port 2", PORT2);
  m_Port2->registerObserver(NotificationsDispatcher::instance());
  m_Port3 = new ComputerLogicBuffer(PORT, PORT_VALUE_SIZE, "Port 3", PORT3);
  m_Port3->registerObserver(NotificationsDispatcher::instance());

  /* ALU registers*/
  m_ALURegA = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "ALU Register A", ALU_REG_A);
  m_ALURegA->registerObserver(NotificationsDispatcher::instance());

  m_ALURegMBR = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "ALU Register MBR", ALU_REG_MBR);
  m_ALURegMBR->registerObserver(NotificationsDispatcher::instance());

  m_ALURegRes = new ComputerLogicBuffer(REGISTER, DATA_REG_SIZE, "ALU Register Result", ALU_REG_RES);
  m_ALURegRes->registerObserver(NotificationsDispatcher::instance());

  /* Memory */
  m_Memory = new ComputerLogicMemory(MEMORY_SIZE, "Memory", MEMORY_ID);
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
