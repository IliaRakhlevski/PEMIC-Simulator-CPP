#pragma once
#include <string>
#include <vector>


namespace StringUtils
{
  // The parts of the text between the delimiters, without empty ones
  std::vector<std::string> split(const std::string &text, const std::string &delimiters);

  std::string trim(const std::string &text);

  bool isNumber(const std::string &text);          // digits, '-' is allowed before them
  bool toInt(const std::string &text, int &number);    // false if it is not a number or does not fit into int
  bool isAddress(const std::string &text);         // 0 - 32767
  bool isAddressing(const std::string &text);      // 0 or 1
}
