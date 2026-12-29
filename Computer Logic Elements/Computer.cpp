#include "Computer.h"
#include <array>


const std::array<Computer::BufferPointer, ComputerState::BUFFER_COUNT> Computer::buffers =
{
  &Computer::m_RegA, &Computer::m_RegMBR, &Computer::m_RegPC, &Computer::m_RegX,
  &Computer::m_RegMAR, &Computer::m_RegICODE, &Computer::m_RegIR,
  &Computer::m_RegE, &Computer::m_RegF, &Computer::m_RegM, &Computer::m_RegZ,
  &Computer::m_RegO, &Computer::m_RegS, &Computer::m_RegC,
  &Computer::m_RegRES, &Computer::m_RegSW,
  &Computer::m_BusMEM_RW, &Computer::m_BusMEM_Data, &Computer::m_BusMEM_Add,
  &Computer::m_BusIO_RW, &Computer::m_BusIO_Data, &Computer::m_BusIO_Add,
  &Computer::m_Port0, &Computer::m_Port1, &Computer::m_Port2, &Computer::m_Port3,
  &Computer::m_ALURegA, &Computer::m_ALURegMBR, &Computer::m_ALURegRes
};


ComputerLogicBuffer& Computer::getPort(int number)
{
  const std::array<ComputerLogicBuffer*, PORT_COUNT> ports = { &m_Port0, &m_Port1, &m_Port2, &m_Port3 };
  return *ports.at(number);
}


std::vector<const ComputerLogicElement*> Computer::getElements() const
{
  std::vector<const ComputerLogicElement*> elements = { &m_RegINT };
  for (BufferPointer buffer : buffers)
    elements.push_back(&(this->*buffer));
  return elements;
}


const ComputerLogicElement* Computer::findElement(const std::string &name) const
{
  for (const ComputerLogicElement *element : getElements())
    if (element->getElementName() == name)
      return element;
  for (const ComputerLogicBuffer &cell : m_Memory.getCells())
    if (cell.getElementName() == name)
      return &cell;
  return nullptr;
}


ComputerState Computer::getState() const
{
  ComputerState state;
  for (std::size_t i = 0; i < buffers.size(); i++)
    state.buffers[i] = (this->*buffers[i]).getValue();
  state.interrupts = m_RegINT.getAllBits();
  return state;
}


void Computer::setState(const ComputerState &state)
{
  for (std::size_t i = 0; i < buffers.size(); i++)
  {
    ComputerLogicBuffer &buffer = this->*buffers[i];
    if (buffer.getValue() != state.buffers[i])
      buffer.setValue(state.buffers[i]);
  }
  m_RegINT.setAllBits(state.interrupts);
}


void Computer::resetAll()
{
  for (BufferPointer buffer : buffers)
    (this->*buffer).clearValue();
  m_RegINT.clearValue();
  m_Memory.clearMemory();
}
