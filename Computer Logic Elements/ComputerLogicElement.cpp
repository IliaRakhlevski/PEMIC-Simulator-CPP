#include "ComputerLogicElement.h"
#include <utility>


ComputerLogicElement::ComputerLogicElement(const Notifier &notifier, ElementType type, std::string name) :
  m_Notifier(notifier), m_ElementType(type), m_ElementName(std::move(name))
{
}
