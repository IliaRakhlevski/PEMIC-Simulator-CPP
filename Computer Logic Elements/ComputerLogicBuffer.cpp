#include "ComputerLogicBuffer.h"
#include <utility>


ComputerLogicBuffer::ComputerLogicBuffer(const Notifier &notifier, ElementType type, int size, std::string name) :
  ComputerLogicElement(notifier, type, std::move(name)), bufferSize(size), value(std::make_unique<AssemblerData>(0))
{
}


void ComputerLogicBuffer::setValue(const Assembler &newValue)
{
  value = newValue.copyValue();
  notifyChanged();
}


void ComputerLogicBuffer::clearValue()
{
  if (getCommand() == nullptr && getNumber() == 0)   // already clear
    return;

  setValue(AssemblerData(0));
}
