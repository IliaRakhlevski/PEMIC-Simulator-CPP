#include "ComputerLogicBuffer.h"
#include "../Assembler Program/InstructionTable.h"
#include <utility>


ComputerLogicBuffer::ComputerLogicBuffer(const Notifier &notifier, ElementType type, int size, std::string name) :
  ComputerLogicElement(notifier, type, std::move(name)), bufferSize(size), value(getInitialValue())
{
}


Word ComputerLogicBuffer::getInitialValue() const
{
  return getElementType() == ElementType::MEM_CELL ? Word() : Word::fromNumber(0);
}


void ComputerLogicBuffer::setValue(const Word &newValue)
{
  value = newValue;
  notifyChanged();
}


void ComputerLogicBuffer::clearValue()
{
  const Word initial = getInitialValue();
  if (value != initial)
    setValue(initial);
}


std::string ComputerLogicBuffer::getValueText() const
{
  return InstructionTable::getText(value);
}


std::string ComputerLogicBuffer::getBitsText() const
{
  return value.getBitsText().substr(Word::SIZE - bufferSize);
}
