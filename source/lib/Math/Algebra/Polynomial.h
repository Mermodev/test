#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../Core/Type.h"

class Polynomial{
  private:
    Short Degree;
    std::vector<Double> Coefficients;
  public:
    // --- Constructors ---
    Polynomial() : Degree(0), Coefficients({Double(0)}) {}
    Polynomial(const Polynomial& other) = default;
    Polynomial(std::vector<Double> _Coefficients){
      if(_Coefficients.empty())
        _Coefficients.push_back(Double(0));
      Coefficients = _Coefficients;
      Degree = Short(int(Coefficients.size()) - 1);
    }
    // --- Accessors ---
    Short GetDegree() const noexcept{ return Degree; }
    Double GetCoefficient(int Index) const noexcept{
      return (Index >= 0 && Index <= (int)Degree) ? Coefficients[Index] : Double(0);
    }
    // --- Arithmetic operators ---
    Polynomial operator+ (const Polynomial& other) const{
      std::vector<Double> Result((int)std::max(Degree, other.Degree) + 1);
      for(int i = 0; i < (int)Result.size(); i++){
        if(i <= (int)Degree)
          Result[i] += Coefficients[i];
        if(i <= (int)other.Degree)
          Result[i] += other.Coefficients[i];
      }
      return Polynomial(Result);
    }
    Polynomial operator- (const Polynomial& other) const{
      std::vector<Double> Result((int)std::max(Degree, other.Degree) + 1);
      for(int i = 0; i < (int)Result.size(); i++){
        if(i <= (int)Degree)
          Result[i] += Coefficients[i];
        if(i <= (int)other.Degree)
          Result[i] -= other.Coefficients[i];
      }
      return Polynomial(Result);
    }
    Polynomial operator* (const Double& offset) const{
      std::vector<Double> Result((int)Degree + 1);
      for(int i = 0; i <= (int)Degree; i++)
        Result[i] = Coefficients[i] * offset;
      return Polynomial(Result);
    }
    Polynomial operator* (const Polynomial& other) const{
      std::vector<Double> Result((int)Degree + (int)other.Degree + 1);
      for(int i = 0; i <= (int)Degree; i++)
        for(int j = 0; j <= (int)other.Degree; j++)
          Result[i + j] += Coefficients[i] * other.Coefficients[j];
      return Polynomial(Result);
    }
    Polynomial& operator= (const Polynomial& other){
      Coefficients = other.Coefficients;
      Degree = other.Degree;
      return *this;
    }
    Polynomial& operator+= (const Polynomial& other){ return *this = *this + other; }
    Polynomial& operator-= (const Polynomial& other){ return *this = *this - other; }
    Polynomial& operator*= (const Polynomial& other){ return *this = *this * other; }
    Polynomial& operator*= (const Double& offset){ return *this = *this * offset; }
    // --- Polynomial evaluation ---
    Double Evaluate(const Double& X) const{
      Double Result = 0;
      Double Exponent = 1;
      for(int i = 0; i <= (int)Degree; i++){
        Result += Coefficients[i] * Exponent;
        Exponent *= X;
      }
      return Result;
    }
    // --- Interpolation ---
    static Polynomial Interpolate(const std::vector<Double>& X, const std::vector<Double>& Y){
      if(X.size() != Y.size() || X.empty()){
        LogError("Polynomial.h", "Polynomial::Interpolate", "Detected mismatched or empty sample points.");
        return Polynomial();
      }
      const int N = (int)X.size();
      Polynomial Result;
      for(int i = 0; i < N; i++){
        Polynomial Term({Y[i]});
        for(int j = 0; j < N; j++){
          if(j == i)
            continue;
          const Double Denominator = X[i] - X[j];
          if(Denominator == Double(0)){
            LogError("Polynomial.h", "Polynomial::Interpolate", "Detected duplicate x-coordinate among sample points.");
            continue;
          }
          const Polynomial Factor({ -X[j] / Denominator, Double(1) / Denominator });
          Term = Term * Factor;
        }
        Result = Result + Term;
      }
      return Result;
    }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Polynomial& P){
      int Count;
      In >> Count;
      if(Count <= 0){
        LogError("Polynomial.h", "operator>>(Polynomial)", "Detected invalid coefficient count.");
        P = Polynomial();
        return In;
      }
      std::vector<Double> ReadCoefficients(Count);
      for(int i = 0; i < Count; i++)
        In >> ReadCoefficients[i];
      P = Polynomial(ReadCoefficients);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Polynomial& P){
      bool First = true;
      for(int i = (int)P.Degree; i >= 0; i--){
        const Double Coefficient = P.Coefficients[i];
        if(Coefficient == Double(0) && !(First && i == 0))
          continue;
        const bool Negative = Coefficient < Double(0);
        const Double Magnitude = Negative ? -Coefficient : Coefficient;
        if(First)
          Out << (Negative ? "-" : "");
        else
          Out << (Negative ? " - " : " + ");
        if(i == 0 || !(Magnitude == Double(1)))
          Out << Magnitude;
        if(i > 0){
          if(!(Magnitude == Double(1)))
            Out << "*";
          Out << "x";
          if(i > 1)
            Out << "^" << i;
        }
        First = false;
      }
      if(First)
        Out << "0";
      return Out;
    }
    // --- Terminal graphing ---
    void Plot(std::ostream& Out = std::cout, const Double& XMin = Double(0), const Double& XMax = Double(100), const Double& YMin = Double(0), const Double& YMax = Double(100), int Width = 101, int Height = 41) const{
      std::vector<std::string> Grid(Height, std::string(Width, ' '));
      const int ZeroRow = (int)std::round(double((YMax - Double(0)) / (YMax - YMin) * Double(Height - 1)));
      const int ZeroCol = (int)std::round(double((Double(0) - XMin) / (XMax - XMin) * Double(Width - 1)));
      if(ZeroRow >= 0 && ZeroRow < Height)
        for(int Col = 0; Col < Width; Col++)
          if(Grid[ZeroRow][Col] == ' ')
            Grid[ZeroRow][Col] = '-';
      if(ZeroCol >= 0 && ZeroCol < Width)
        for(int Row = 0; Row < Height; Row++)
          if(Grid[Row][ZeroCol] == ' ')
            Grid[Row][ZeroCol] = '|';
      if(ZeroRow >= 0 && ZeroRow < Height && ZeroCol >= 0 && ZeroCol < Width)
        Grid[ZeroRow][ZeroCol] = '+';
      for(int Col = 0; Col < Width; Col++){
        const Double X = XMin + (XMax - XMin) * Double(Col) / Double(Width - 1);
        const Double Y = Evaluate(X);
        if(Y < YMin || Y > YMax)
          continue;
        const int Row = (int)std::round(double((YMax - Y) / (YMax - YMin) * Double(Height - 1)));
        if(Row >= 0 && Row < Height)
          Grid[Row][Col] = '*';
      }
      const int LabelWidth = 8;
      for(int Row = 0; Row < Height; Row++){
        const bool ShowLabel = (Row % 8 == 0) || (Row == Height - 1);
        if(ShowLabel){
          const Double YValue = YMax - (YMax - YMin) * Double(Row) / Double(Height - 1);
          char Buffer[LabelWidth + 1];
          snprintf(Buffer, sizeof(Buffer), "%6.1f |", double(YValue));
          Out << Buffer;
        } else {
          Out << std::string(LabelWidth - 1, ' ') << "|";
        }
        Out << Grid[Row] << "\n";
      }
      Out << std::string(LabelWidth, ' ') << "+" << std::string(Width, '-') << "\n";
      Out << std::string(LabelWidth + 1, ' ');
      for(int Col = 0; Col < Width; Col += 10){
        const Double XValue = XMin + (XMax - XMin) * Double(Col) / Double(Width - 1);
        char Buffer[16];
        snprintf(Buffer, sizeof(Buffer), "%-10.1f", double(XValue));
        Out << Buffer;
      }
      Out << "\n";
    }
};
