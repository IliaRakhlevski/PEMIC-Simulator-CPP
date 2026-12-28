#pragma once
#include "../Observer/ISimulatorObserver.h"
#include <fstream>
#include <string>


// Writes every step to a text file; an old file is overwritten
class FileLog : public ISimulatorObserver
{
  std::ofstream file;

public:

  explicit FileLog(const std::string &path) : file(path) {}

  void onStep(const std::string &text) override
  {
    file << text << std::endl;
  }
};
