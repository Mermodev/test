#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"

/**
 * @brief Polynomial with Double coefficients (index = power) with `+`, `-`, `*` (polynomial or Double) and stream operators.
 */
class Polynomial{
  private:
    Short degree;
    std::vector<Double> coefficients;
  public:
    // --- Constructors ---
    /**
     * @brief Constructs a default Polynomial.
     */
    Polynomial() : degree(0), coefficients({Double(0)}) {}
    Polynomial(const Polynomial& other) = default;
    /**
     * @brief Builds from coefficients, lowest power first.
     *
     * @param _Coefficients Coefficients, lowest power first.
     */
    Polynomial(std::vector<Double> _Coefficients){
      if(_Coefficients.empty())
        _Coefficients.push_back(Double(0));
      coefficients = _Coefficients;
      degree = Short(int(coefficients.size()) - 1);
    }
    // --- Accessors ---
    /**
     * @brief Returns the degree.
     *
     * @return The degree.
     */
    Short getDegree() const noexcept{ return degree; }
    /**
     * @brief Returns the coefficient of x^Index, 0 outside the range.
     *
     * @param Index Zero based index.
     * @return The coefficient of x^Index, 0 outside the range.
     */
    Double getCoefficient(int Index) const noexcept{
      return (Index >= 0 && Index <= (int)degree) ? coefficients[Index] : Double(0);
    }
    // --- Arithmetic operators ---
    /**
     * @brief Computes `this + other`.
     *
     * @param other The other object.
     * @return The result of the operation.
     */
    Polynomial operator+ (const Polynomial& other) const{
      std::vector<Double> Result((int)std::max(degree, other.degree) + 1);
      for(int i = 0; i < (int)Result.size(); i++){
        if(i <= (int)degree)
          Result[i] += coefficients[i];
        if(i <= (int)other.degree)
          Result[i] += other.coefficients[i];
      }
      return Polynomial(Result);
    }
    /**
     * @brief Computes `this - other`.
     *
     * @param other The other object.
     * @return The result of the operation.
     */
    Polynomial operator- (const Polynomial& other) const{
      std::vector<Double> Result((int)std::max(degree, other.degree) + 1);
      for(int i = 0; i < (int)Result.size(); i++){
        if(i <= (int)degree)
          Result[i] += coefficients[i];
        if(i <= (int)other.degree)
          Result[i] -= other.coefficients[i];
      }
      return Polynomial(Result);
    }
    /**
     * @brief Computes `this * offset`.
     *
     * @param offset Translation offset.
     * @return The result of the operation.
     */
    Polynomial operator* (const Double& offset) const{
      std::vector<Double> Result((int)degree + 1);
      for(int i = 0; i <= (int)degree; i++)
        Result[i] = coefficients[i] * offset;
      return Polynomial(Result);
    }
    /**
     * @brief Computes `this * other`.
     *
     * @param other The other object.
     * @return The result of the operation.
     */
    Polynomial operator* (const Polynomial& other) const{
      std::vector<Double> Result((int)degree + (int)other.degree + 1);
      for(int i = 0; i <= (int)degree; i++)
        for(int j = 0; j <= (int)other.degree; j++)
          Result[i + j] += coefficients[i] * other.coefficients[j];
      return Polynomial(Result);
    }
    /**
     * @brief Assigns the value of the argument to this object.
     *
     * @param other The other object.
     * @return Reference to this object.
     */
    Polynomial& operator= (const Polynomial& other){
      coefficients = other.coefficients;
      degree = other.degree;
      return *this;
    }
    /**
     * @brief Computes `this += other` in place.
     *
     * @param other The other object.
     * @return Reference to this object.
     */
    Polynomial& operator+= (const Polynomial& other){ return *this = *this + other; }
    /**
     * @brief Computes `this -= other` in place.
     *
     * @param other The other object.
     * @return Reference to this object.
     */
    Polynomial& operator-= (const Polynomial& other){ return *this = *this - other; }
    /**
     * @brief Computes `this *= other` in place.
     *
     * @param other The other object.
     * @return Reference to this object.
     */
    Polynomial& operator*= (const Polynomial& other){ return *this = *this * other; }
    /**
     * @brief Computes `this *= offset` in place.
     *
     * @param offset Translation offset.
     * @return Reference to this object.
     */
    Polynomial& operator*= (const Double& offset){ return *this = *this * offset; }
    // --- Polynomial evaluation ---
    /**
     * @brief Returns the value at X.
     *
     * @param X X coordinate or value.
     * @return The value at X.
     */
    Double evaluate(const Double& X) const{
      Double Result = 0;
      Double Exponent = 1;
      for(int i = 0; i <= (int)degree; i++){
        Result += coefficients[i] * Exponent;
        Exponent *= X;
      }
      return Result;
    }
    // --- Interpolation ---
    /**
     * @brief Returns the Lagrange polynomial through the points.
     *
     * @param X X coordinate or value.
     * @param Y Y coordinate or value.
     * @return The Lagrange polynomial through the points.
     */
    static Polynomial interpolate(const std::vector<Point> Points){
      if(Points.empty()){
        LogError("Polynomial.h", "Polynomial::interpolate", "Polynomial must interpolate through at least one point.", {MakeVar("Points.size()", Points.size())});
        return Polynomial();
      }
      const int N = (int)Points.size();
      Polynomial Result;
      for(int i = 0; i < N; i++){
        Polynomial Term({Points[i].y});
        for(int j = 0; j < N; j++){
          if(j == i)
            continue;
          const Double Denominator = Points[i].x - Points[j].x;
          if(Denominator == Double(0)){
            LogError("Polynomial.h", "Polynomial::interpolate", "Detected duplicate x-coordinate among sample points.", {DEBUG_VAR(i), DEBUG_VAR(j), MakeVar("Points[i].x", Points[i].x)});
            continue;
          }
          const Polynomial Factor({ -Points[j].x / Denominator, Double(1) / Denominator });
          Term = Term * Factor;
        }
        Result = Result + Term;
      }
      return Result;
    }

    /**
     * @brief Returns the Hermite polynomial through the given stationary points.
     *
     * Each point (x_i, y_i) satisfies:
     *   P(x_i) = y_i
     *   P'(x_i) = 0
     *
     * @param Points The stationary points to interpolate through.
     * @return The Hermite polynomial satisfying the constraints.
     */
    static Polynomial interpolateHermite(const std::vector<Point>& Points){
      if(Points.empty()){
        LogError("Polynomial.h", "Polynomial::interpolateHermite", "Polynomial must interpolate through at least one point.", {MakeVar("Points.size()", Points.size())});
        return Polynomial();
      }
      const int N = (int)Points.size();
      for(int i = 0; i < N; i++)
        for(int j = i + 1; j < N; j++)
          if(Points[i].x == Points[j].x){
            LogError("Polynomial.h", "Polynomial::interpolateHermite", "Detected duplicate x-coordinate among stationary points.", {DEBUG_VAR(i), DEBUG_VAR(j), MakeVar("Points[i].x", Points[i].x)});
            return Polynomial();
          }
      Polynomial Result;
      for(int i = 0; i < N; i++){
        Polynomial LagrangeBasis({Double(1)});
        Double DerivativeSum = Double(0);
        for(int j = 0; j < N; j++){
          if(j == i)
            continue;
          const Double Denominator = Points[i].x - Points[j].x;
          const Polynomial Factor({-Points[j].x / Denominator, Double(1) / Denominator});
          LagrangeBasis = LagrangeBasis * Factor;
          DerivativeSum += Double(1) / Denominator;
        }
        const Polynomial SquaredBasis = LagrangeBasis * LagrangeBasis;
        const Polynomial HermiteFactor({Double(1) + Double(2) * DerivativeSum * Points[i].x, Double(-2) * DerivativeSum});
        const Polynomial Term = Polynomial({Points[i].y}) * SquaredBasis * HermiteFactor;
        Result = Result + Term;
      }
      return Result;
    }

    // --- Input/Output operators ---
    /**
     * @brief Overloaded operator `>>`.
     *
     * @param In Input value.
     * @param P The point to test.
     * @return Reference to this object.
     */
    friend std::istream& operator>> (std::istream& In, Polynomial& P){
      int Count;
      In >> Count;
      if(Count <= 0){
        LogError("Polynomial.h", "operator>>(Polynomial)", "Detected invalid coefficient count.", {DEBUG_VAR(Count)});
        P = Polynomial();
        return In;
      }
      std::vector<Double> ReadCoefficients(Count);
      for(int i = 0; i < Count; i++)
        In >> ReadCoefficients[i];
      P = Polynomial(ReadCoefficients);
      return In;
    }
    /**
     * @brief Overloaded operator `<<`.
     *
     * @param Out Output stream.
     * @param P The point to test.
     * @return Reference to this object.
     */
    friend std::ostream& operator<< (std::ostream& Out, const Polynomial& P){
      bool First = true;
      for(int i = (int)P.degree; i >= 0; i--){
        const Double Coefficient = P.coefficients[i];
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
    /**
     * @brief Draws the graph in text.
     *
     * @param Out Output stream.
     * @param XMin Smallest x value shown.
     * @param XMax Largest x value shown.
     * @param YMin Smallest y value shown.
     * @param YMax Largest y value shown.
     * @param Width Width.
     * @param Height Height.
     */
    void plot(std::ostream& Out = std::cout, const Double& XMin = Double(0), const Double& XMax = Double(100), const Double& YMin = Double(0), const Double& YMax = Double(100), int Width = 101, int Height = 41) const{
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
        const Double Y = evaluate(X);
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
