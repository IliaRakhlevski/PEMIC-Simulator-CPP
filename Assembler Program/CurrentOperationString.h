#pragma once
#include <string>
#include "..\Observer\Observer.h"

class CurrentOperationString : public Notifier
{
  std::string currentOperString;

public:

  void setString(std::string _string);
  std::string getString();
  CurrentOperationString();
  ~CurrentOperationString();

};

