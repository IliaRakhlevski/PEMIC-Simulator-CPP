#pragma once
#include "AssemblerLine.h"
#include "Compiler.h"
#include <vector>
#include <string>
#include <algorithm>
using namespace std;


class StringUtils
{

public:
  static void split(vector<string> &strings, string text, string delim, bool full = true);
  static bool isNumber(string line);
  static bool isAddress(string line);
  static bool isAddressing(string line);
  static string StringUtils::trim(const std::string &s);

  StringUtils();
  ~StringUtils();
};


