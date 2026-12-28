#include "ComputerLogicElement.h"



ComputerLogicElement::ComputerLogicElement(const Notifier &notifier, int type, const char* name) : m_Notifier(notifier), m_ElementType(type), m_ElementName(name)
{
}


int ComputerLogicElement::getElementType() const
{
  return m_ElementType;
}


const char* ComputerLogicElement::getElementName() const
{
  const char *c_name = m_ElementName.c_str();
  return c_name;
}
