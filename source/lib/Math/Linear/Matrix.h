#pragma once
#include <vector>
#include "../../Debug.h"
#include "../Core/Core.h"

template<typename T>
struct Matrix{
  Integer Height = 1;
  Integer Width = 1;
  vector<vector<T>> Values = vector<vector<T>>(1, vector<T>(1, T()));

  Matrix(){}

  Matrix(vector<vector<T>> _Values){
    if(_Values.size() == 0 || _Values[0].size() == 0){
      LogError("Matrix.h", "Matrix(vector<vector<T>>)", "Input vector cannot be empty.");
      return;
    }
    for(int I = 1; I < int(_Values.size()); I++){
      if(_Values[I].size() != _Values[I - 1].size()){
        LogError("Matrix.h", "Matrix(vector<vector<T>>)", "Input vector is not rectangular.");
        return;
      }
    }
    Height = Integer(_Values.size());
    Width = Integer(_Values[0].size());
    Values = _Values;
  }

  Matrix(int _Height, int _Width){
    if(_Height <= 0 || _Width <= 0){
      LogError("Matrix.h", "Matrix(int, int)", "Input parameters must be positive.");
      return;
    }
    Height = _Height;
    Width = _Width;
    Values = vector<vector<T>>(Height, vector<T>(Width, T()));
  }

  static T Magnitude(T Value){
    return Value < 0 ? -Value : Value;
  }

  static Matrix Zero(int _Height, int _Width){
    return Matrix(_Height, _Width);
  }

  static Matrix Identity(int Size){
    Matrix Out(Size, Size);
    for(int I = 0; I < Out.Height; I++)
      Out.Values[I][I] = 1;
    return Out;
  }

  Matrix operator+ (const T& Other) const{
    Matrix Result = *this;
    for(int Row = 0; Row < Height; Row++)
      for(int Col = 0; Col < Width; Col++)
        Result.Values[Row][Col] += Other;
    return Result;
  }

  Matrix operator+ (const Matrix& Other) const{
    if(Width != Other.Width || Height != Other.Height){
      LogError("Matrix.h", "operator+(Matrix)", "The matrixes have different sizes.");
      return *this;
    }
    Matrix Result = *this;
    for(int Row = 0; Row < Height; Row++)
      for(int Col = 0; Col < Width; Col++)
        Result.Values[Row][Col] += Other.Values[Row][Col];
    return Result;
  }

  Matrix operator- (const T& Other) const{
    Matrix Result = *this;
    for(int Row = 0; Row < Height; Row++)
      for(int Col = 0; Col < Width; Col++)
        Result.Values[Row][Col] -= Other;
    return Result;
  }

  Matrix operator- (const Matrix& Other) const{
    if(Width != Other.Width || Height != Other.Height){
      LogError("Matrix.h", "operator-(Matrix)", "The matrixes have different sizes.");
      return *this;
    }
    Matrix Result = *this;
    for(int Row = 0; Row < Height; Row++)
      for(int Col = 0; Col < Width; Col++)
        Result.Values[Row][Col] -= Other.Values[Row][Col];
    return Result;
  }

  Matrix operator* (const Matrix& Other) const{
    if(Width != Other.Height){
      LogError("Matrix.h", "operator*(Matrix)", "The matrixes don't have common edge.");
      return *this;
    }
    Matrix Result(Height, Other.Width);
    for(int Row = 0; Row < Height; Row++)
      for(int Common = 0; Common < Width; Common++)
        for(int Col = 0; Col < Other.Width; Col++)
          Result.Values[Row][Col] += Values[Row][Common] * Other.Values[Common][Col];
    return Result;
  }

  Matrix Transpose() const{
    Matrix Result(Width, Height);
    for(int Row = 0; Row < Height; Row++)
      for(int Col = 0; Col < Width; Col++)
        Result.Values[Col][Row] = Values[Row][Col];
    return Result;
  }

  T Trace() const{
    if(Height != Width){
      LogError("Matrix.h", "Trace()", "The matrix is not square.");
      return 0;
    }
    T Out = 0;
    for(int I = 0; I < Height; I++)
      Out += Values[I][I];
    return Out;
  }

  T Determinant() const{
    if(Height != Width){
      LogError("Matrix.h", "Determinant()", "The matrix is not square.");
      return 0;
    }
    int N = (int)Height;
    vector<vector<T>> A = Values;
    bool Flip = false;
    T Prev = 1;
    for(int K = 0; K < N - 1; K++){
      int Best = K;
      for(int I = K + 1; I < N; I++)
        if(Magnitude(A[I][K]) > Magnitude(A[Best][K]))
          Best = I;
      if(A[Best][K] == 0)
        return 0;
      if(Best != K){
        vector<T> Tmp = A[K];
        A[K] = A[Best];
        A[Best] = Tmp;
        Flip = !Flip;
      }
      for(int I = K + 1; I < N; I++)
        for(int J = K + 1; J < N; J++)
          A[I][J] = (A[I][J] * A[K][K] - A[I][K] * A[K][J]) / Prev;
      Prev = A[K][K];
    }
    T Out = A[N - 1][N - 1];
    return Flip ? -Out : Out;
  }

  Matrix Inverse() const{
    if(Height != Width){
      LogError("Matrix.h", "Inverse()", "The matrix is not square.");
      return *this;
    }
    int N = (int)Height;
    Matrix A = *this;
    Matrix Out = Identity(N);
    for(int Col = 0; Col < N; Col++){
      int Best = Col;
      for(int I = Col + 1; I < N; I++)
        if(Magnitude(A.Values[I][Col]) > Magnitude(A.Values[Best][Col]))
          Best = I;
      if(Magnitude(A.Values[Best][Col]) <= T(1e-12)){
        LogError("Matrix.h", "Inverse()", "The matrix is singular.");
        return *this;
      }
      if(Best != Col){
        vector<T> Tmp = A.Values[Col];
        A.Values[Col] = A.Values[Best];
        A.Values[Best] = Tmp;
        Tmp = Out.Values[Col];
        Out.Values[Col] = Out.Values[Best];
        Out.Values[Best] = Tmp;
      }
      T Pivot = A.Values[Col][Col];
      for(int J = 0; J < N; J++){
        A.Values[Col][J] /= Pivot;
        Out.Values[Col][J] /= Pivot;
      }
      for(int I = 0; I < N; I++){
        if(I == Col)
          continue;
        T Factor = A.Values[I][Col];
        if(Factor == 0)
          continue;
        for(int J = 0; J < N; J++){
          A.Values[I][J] -= Factor * A.Values[Col][J];
          Out.Values[I][J] -= Factor * Out.Values[Col][J];
        }
      }
    }
    return Out;
  }

  Matrix Power(Long Exponent) const{
    if(Height != Width){
      LogError("Matrix.h", "Power(Long)", "The matrix is not square.");
      return *this;
    }
    Matrix Base = *this;
    if(Exponent < 0){
      Base = Inverse();
      Exponent = -Exponent;
    }
    Matrix Out = Identity(Height);
    while(Exponent > 0){
      if(Exponent & 1)
        Out = Out * Base;
      Exponent >>= 1;
      if(Exponent > 0)
        Base = Base * Base;
    }
    return Out;
  }
};
