#pragma once
#include "../Observer/ISimulatorObserver.h"
#include <iostream>


// Prints every step to the console
class ConsoleView : public ISimulatorObserver
{
public:

  void on_step(const std::string &text) override
  {
    std::cout << text << std::endl;
  }
};
