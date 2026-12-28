#pragma once
#include <vector>
#include <string>
using namespace std;


class StringUtils
{

public:
  static void split(vector<string> &strings, string text, string delim);
  static bool isNumber(string line);
  static bool toInt(const string &line, int &number);   // false if it is not a number or does not fit into int
  static bool isAddress(string line);
  static bool isAddressing(string line);
  static string trim(const std::string &s);
};
