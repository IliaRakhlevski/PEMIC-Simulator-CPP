#include "ComputerLogicBuffer.h"



ComputerLogicBuffer::ComputerLogicBuffer(const Notifier &notifier, int type, size_t size, const char* name, int id) :
  ComputerLogicElement(notifier, type, name, id), bufferSize(size), value(nullptr)
{
}


Assembler* ComputerLogicBuffer::getValue() const
{
  return value->getValue();
}




string ComputerLogicBuffer::getValueText() const
{
  return value != nullptr ? value->toString() : "";
}


void ComputerLogicBuffer::setValue(Assembler *new_value)
{
  if (new_value == NULL)
    return;

  delete value;
  value = new_value->copyValue();

  notifyChanged();
}


void ComputerLogicBuffer::clearValue()
{
	if (value == nullptr)
	{
		value = new AssemblerData(0); // first value of a new element, not a change
		return;
	}

	if (value->getType() == ASSEMBER_DATA && ((AssemblerData *)value)->getNumber() == 0) // already clear
		return;

	delete value;
	value = new AssemblerData(0);
	notifyChanged();
}


size_t ComputerLogicBuffer::getBufferSize() const
{
  return bufferSize;
}


int ComputerLogicBuffer::getValueType()
{
  return ComputerLogicElement::getElementType();
}


void ComputerLogicBuffer::printElement() const
{
  ComputerLogicElement::printElement();

  cout << "Buffer: ";
  cout << endl << endl;
}


ComputerLogicBuffer::~ComputerLogicBuffer()
{
  delete value;
}

