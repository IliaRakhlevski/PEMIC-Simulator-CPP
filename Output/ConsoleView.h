#pragma once
#include "../Observer/ISimulatorObserver.h"
#include <iostream>
#include <string>


// Prints every step to the console
class ConsoleView : public ISimulatorObserver
{
public:

  void onStep(const std::string &text) override
  {
    std::cout << text << std::endl;
  }
};
