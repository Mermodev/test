#pragma once 

#include<iostream>
using namespace std;

void LogError(string OriginLib, string OriginFunction, string ErrorMessage){
  cout << "----- DEBUG -----\n";
  cout << "An error ocurred in " << OriginLib << "::" << "OriginFunction" << '\n';
  cout << "Error: " << ErrorMessage << '\n';
  cout << "-----------------\n";
}
