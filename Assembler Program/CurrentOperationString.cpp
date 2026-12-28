#include "CurrentOperationString.h"

void CurrentOperationString::setString(std::string _string)
{
  currentOperString = _string;
  ObserverParamsCurrentString *observParams = new ObserverParamsCurrentString(currentOperString);
  notifyObservers(observParams);
}

std::string CurrentOperationString::getString()
{
  return currentOperString;
}

CurrentOperationString::CurrentOperationString()
{
}


CurrentOperationString::~CurrentOperationString()
{
}
