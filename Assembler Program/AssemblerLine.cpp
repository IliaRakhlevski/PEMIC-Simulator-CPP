#include "AssemblerLine.h"
#include <cstdlib>




AssemblerLine::AssemblerLine(size_t location, Assembler* assembler) : lineLocation(location), assemblerParam(assembler)
{
}


AssemblerLine::AssemblerLine(const AssemblerLine& obj)
{
  lineLocation = obj.lineLocation;
  assemblerParam = obj.assemblerParam;
}

AssemblerLine::~AssemblerLine()
{
  delete assemblerParam;
}


AssemblerLine& AssemblerLine::operator=(const AssemblerLine& obj)
{
  if (&obj == this)
    return *this;

  lineLocation = obj.lineLocation;
  assemblerParam = obj.assemblerParam;

  return *this;
}


size_t AssemblerLine::getLineLocation() const
{
  return lineLocation;
}


void AssemblerLine::setLineLocation(size_t location)
{
  lineLocation = location;
}


int Assembler::getType() const
{
  return type;
}


AssemblerCommand::AssemblerCommand(int command, int addressing, size_t address, PerformAssemblerCommand *perform) :
              Assembler(ASSEMBER_COMMAND), assemblerCommand(command), addressingParam(addressing),
              addressParam(address), performCommand(perform)
{

}


AssemblerCommand::~AssemblerCommand() 
{
  delete performCommand;
}


AssemblerCommand::AssemblerCommand(const AssemblerCommand& obj) : Assembler(obj)
{
  assemblerCommand = obj.assemblerCommand;
  addressingParam = obj.addressingParam;
  addressParam = obj.addressParam;
  performCommand = obj.performCommand->getCopy();
  
}


AssemblerCommand& AssemblerCommand::operator=(const AssemblerCommand& obj)
{
  if (&obj == this)
    return *this;

  AssemblerCommand::operator=(obj);

  assemblerCommand = obj.assemblerCommand;
  addressingParam = obj.addressingParam;
  addressParam = obj.addressParam;
  performCommand = obj.performCommand->getCopy();

  return *this;
}


Assembler* AssemblerCommand::getValue()
{  
	return this;
}


Assembler* AssemblerCommand::copyValue()
{
	Assembler* al = new AssemblerCommand(*this);
	al->setCommandString(this->getCommandString());
	return al;
}


void AssemblerCommand::PerformCommand()
{
  if(performCommand != NULL)
    performCommand->PerformCommand(this);
  else
  {
    Log::writeToLog(ERROR, "PerformCommand(): NULL pointer");
    abort();
  }
}


int AssemblerCommand::getAssemblerCommand() const
{
  return assemblerCommand;
}


int AssemblerCommand::getAddressingParam() const
{
  return addressingParam;
}


size_t AssemblerCommand::getAddressParam() const
{
  return addressParam;
}


AssemblerData::AssemblerData(int number) : Assembler(ASSEMBER_DATA), numberData(number)
{
}


AssemblerData::AssemblerData(const AssemblerData& obj) : Assembler(obj)
{
  numberData = obj.numberData;
}


AssemblerData& AssemblerData::operator=(const AssemblerData& obj)
{
  if(&obj == this)
    return *this;

  numberData = obj.numberData;
 
  AssemblerData::operator=(obj);

  return *this;
}


Assembler* AssemblerData::getValue()
{  
	return this;
}


Assembler* AssemblerData::copyValue()
{
	Assembler* al = new AssemblerData(*this);
	al->setCommandString(this->getCommandString());
	return al;	
}


int AssemblerData::getNumber() const
{
  return numberData;
}

