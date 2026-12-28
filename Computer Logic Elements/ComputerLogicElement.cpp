#include "ComputerLogicElement.h"



ComputerLogicElement::ComputerLogicElement(const Notifier &notifier, int type, const char* name, int id) : m_Notifier(notifier), m_ElementType(type), m_ElementName(name), m_ElementId(id)
{
}


int ComputerLogicElement::getElementType() const
{
  return m_ElementType;
}


int ComputerLogicElement::getElementID() const
{
  return m_ElementId;
}


const char* ComputerLogicElement::getElementName() const
{
  const char *c_name = m_ElementName.c_str();
  return c_name;
}


void ComputerLogicElement::printElement() const
{
  cout << "Element Name: " << m_ElementName << ", Element Type: "
    << ComputerLogicElementType::getComputerLogicElementTypeName(m_ElementType) << endl;
}



ComputerLogicElement::~ComputerLogicElement()
{
}
