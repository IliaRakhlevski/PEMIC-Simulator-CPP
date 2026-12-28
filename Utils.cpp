#include "Utils.h"





unsigned long Utils::getNextExternalID()
{
  static unsigned long ext_id = 1000;
  return ext_id++;
}


void Utils::printVector(vector<string> vec)
{
  for (string var : vec)
    cout << var.c_str() << " ";
  cout << endl;
}





Utils::Utils()
{
}


Utils::~Utils()
{
}
