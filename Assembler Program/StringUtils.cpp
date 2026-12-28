#include "StringUtils.h"
#include <algorithm>
#include <cctype>
#include <charconv>




void StringUtils::split(vector<string> &strings, string text, string delim)
{
  size_t start = text.find_first_not_of(delim);
  while (start != string::npos)
  {
    const size_t end = text.find_first_of(delim, start);
    strings.push_back(text.substr(start, end - start));
    start = text.find_first_not_of(delim, end);
  }
}


// check if string can be number
bool StringUtils::isNumber(string line)
{
  short start = 0;
  if (line[0] == '-')  // negative number
  {
    if (line.length() == 1) 
      return false;
    start = 1;
  }
  for (int i = start; i < static_cast<int>(line.length()); i++)
  {
    if (line[i] < '0' || line[i] > '9') 
      return false;
  }
  return true;
}


bool StringUtils::toInt(const string &line, int &number)
{
  const char *end = line.data() + line.size();
  const from_chars_result result = from_chars(line.data(), end, number);
  return result.ec == errc() && result.ptr == end;
}


// check if string can be address 0 - 32767
bool StringUtils::isAddress(string line)
{
  int number = 0;
  return toInt(line, number) && number >= 0 && number <= 32767;
}


// check if string can be addressing mode 0, 1
bool StringUtils::isAddressing(string line)
{
  int number = 0;
  return toInt(line, number) && (number == 0 || number == 1);
}


string StringUtils::trim(const std::string &s)
{
  auto wsfront = find_if_not(s.begin(), s.end(), [](int c) {return isspace(c);});
  auto wsback = find_if_not(s.rbegin(), s.rend(), [](int c) {return isspace(c);}).base();
  return (wsback <= wsfront ? std::string() : std::string(wsfront, wsback));
}
