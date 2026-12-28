#include "ComputerLogicBuffer.h"



ComputerLogicBuffer::ComputerLogicBuffer(int type, size_t size, const char* name, int id) :
  ComputerLogicElement(type, name, id), bufferSize(size), value(nullptr)
{
}


Assembler* ComputerLogicBuffer::getValue(bool notif)
{
  if (notif)
  {
    ObserverParamsBufferChanges *observParams = new ObserverParamsBufferChanges(GET_VALUE, this);
    notifyObservers(observParams);
  }
  
  return value->getValue();
}




void ComputerLogicBuffer::setValue(Assembler *new_value, bool notif)
{
  if (new_value == NULL)
    return;

  delete value;
  value = new_value->copyValue();

  if (notif)
  {
    ObserverParamsBufferChanges *observParams = new ObserverParamsBufferChanges(SET_VALUE, this);
    notifyObservers(observParams);
  }
}


void ComputerLogicBuffer::clearValue(bool notif)
{ 
	if (value == nullptr)
	{
		value = new AssemblerData(0); // not needed to be cleaned
		notif = false;
	}
	else
	{
		if (value->getType() == ASSEMBER_DATA && ((AssemblerData *)value)->getNumber() == 0) // not needed to be cleaned
			notif = false;
		else
		{
			delete value;
			value = new AssemblerData(0);
		}
	}

	if (notif)
	{
		ObserverParamsBufferChanges *observParams = new ObserverParamsBufferChanges(CLEAR_VALUE, this);
		notifyObservers(observParams);
	}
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
  clearValue();
}

