#include "StringUtils.h"
#include "../Computer Logic Elements/Word.h"
#include <charconv>
#include <system_error>


std::vector<std::string> StringUtils::split(const std::string &text, const std::string &delimiters)
{
  std::vector<std::string> parts;

  std::size_t start = text.find_first_not_of(delimiters);
  while (start != std::string::npos)
  {
    const std::size_t end = text.find_first_of(delimiters, start);
    parts.push_back(text.substr(start, end - start));
    start = text.find_first_not_of(delimiters, end);
  }

  return parts;
}


std::string StringUtils::trim(const std::string &text)
{
  const char *spaces = " \t\n\v\f\r";

  const std::size_t first = text.find_first_not_of(spaces);
  if (first == std::string::npos)
    return "";

  return text.substr(first, text.find_last_not_of(spaces) - first + 1);
}


bool StringUtils::isNumber(const std::string &text)
{
  const std::size_t start = !text.empty() && text[0] == '-' ? 1 : 0;
  return text.size() > start && text.find_first_not_of("0123456789", start) == std::string::npos;
}


bool StringUtils::toInt(const std::string &text, int &number)
{
  const char *end = text.data() + text.size();
  const std::from_chars_result result = std::from_chars(text.data(), end, number);
  return result.ec == std::errc() && result.ptr == end;
}


bool StringUtils::isAddress(const std::string &text)
{
  int number = 0;
  return toInt(text, number) && number >= 0 && number <= Word::MAX_ADDRESS;
}


bool StringUtils::isAddressing(const std::string &text)
{
  int number = 0;
  return toInt(text, number) && (number == 0 || number == 1);
}
