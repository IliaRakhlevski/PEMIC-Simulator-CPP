#pragma once
#include <iostream>
#include <vector>
#include <string>
using namespace std;



class Utils
{

public:
  
  Utils();
  ~Utils();

  static unsigned long getNextExternalID();
  static void printVector(vector<string> vec);
  
};

