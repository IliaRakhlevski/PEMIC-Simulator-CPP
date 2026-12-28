#include "Computer.h"
#include <array>


ComputerLogicBuffer& Computer::getPort(int number)
{
  const std::array<ComputerLogicBuffer*, PORT_COUNT> ports = { &m_Port0, &m_Port1, &m_Port2, &m_Port3 };
  return *ports.at(number);
}


void Computer::resetAll()
{
  m_RegA.clearValue();
  m_RegMBR.clearValue();
  m_RegRES.clearValue();
  m_RegPC.clearValue();
  m_RegX.clearValue();
  m_RegMAR.clearValue();
  m_RegIR.clearValue();
  m_RegICODE.clearValue();
  m_RegSW.clearValue();
  m_RegINT.clearValue();

  m_RegE.clearValue();
  m_RegF.clearValue();
  m_RegM.clearValue();
  m_RegZ.clearValue();
  m_RegO.clearValue();
  m_RegC.clearValue();
  m_RegS.clearValue();

  m_BusMEM_RW.clearValue();
  m_BusMEM_Data.clearValue();
  m_BusMEM_Add.clearValue();
  m_BusIO_RW.clearValue();
  m_BusIO_Data.clearValue();
  m_BusIO_Add.clearValue();

  m_Port0.clearValue();
  m_Port1.clearValue();
  m_Port2.clearValue();
  m_Port3.clearValue();

  m_Memory.clearMemory();

  m_ALURegA.clearValue();
  m_ALURegMBR.clearValue();
  m_ALURegRes.clearValue();
}
