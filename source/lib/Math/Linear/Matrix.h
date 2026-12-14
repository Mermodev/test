#pragma once
#include <vector>
#include "../../Debug.h"
#include "../Core/Core.h"

/**
 * @brief Dense matrix of any number type, fields `height`, `width`, `values`. Supports `+`, `-`, `*` with scalars and matrices, matrix times `vector<T>`, unary `-`, `==`, `!=` and stream output.
 */
template<typename T>
struct Matrix{
  // --- Data ---
  Integer height = 1;
  Integer width = 1;
  vector<vector<T>> values = vector<vector<T>>(1, vector<T>(1, T()));

  // --- Constructors ---
  /**
   * @brief Builds a 1x1 zero matrix.
   */
  Matrix(){}

  /**
   * @brief Builds from rows.
   *
   * @param _values Matrix values, row by row.
   */
  Matrix(vector<vector<T>> _values){
    if(_values.size() == 0 || _values[0].size() == 0){
      LogError("Matrix.h", "Matrix(vector<vector<T>>)", "Input vector cannot be empty.", {MakeVar("_values.size()", _values.size())});
      return;
    }
    for(int I = 1; I < int(_values.size()); I++){
      if(_values[I].size() != _values[I - 1].size()){
        LogError("Matrix.h", "Matrix(vector<vector<T>>)", "Input vector is not rectangular.", {MakeVar("_values.size()", _values.size())});
        return;
      }
    }
    height = Integer(_values.size());
    width = Integer(_values[0].size());
    values = _values;
  }

  /**
   * @brief Builds a zero matrix.
   *
   * @param _height Height.
   * @param _width Width.
   */
  Matrix(int _height, int _width){
    if(_height <= 0 || _width <= 0){
      LogError("Matrix.h", "Matrix(int, int)", "Input parameters must be positive.", {DEBUG_VAR(_height), DEBUG_VAR(_width)});
      return;
    }
    height = _height;
    width = _width;
    values = vector<vector<T>>(int(height), vector<T>(int(width), T()));
  }

  // --- Factories ---
  /**
   * @brief Returns a zero matrix.
   *
   * @param _height Height.
   * @param _width Width.
   * @return A zero matrix.
   */
  static Matrix zero(int _height, int _width){
    return Matrix(_height, _width);
  }

  /**
   * @brief Returns the identity matrix.
   *
   * @param Size Size.
   * @return The identity matrix.
   */
  static Matrix identity(int Size){
    Matrix Out(Size, Size);
    for(int I = 0; I < Out.height; I++)
      Out.values[I][I] = 1;
    return Out;
  }

  // --- Accessors ---
  /**
   * @brief Returns true if height equals width.
   *
   * @return `true` if height equals width.
   */
  bool isSquare() const{
    return height == width;
  }

  /**
   * @brief Returns a reference to the element.
   *
   * @param Row Row index.
   * @param Col Column index.
   * @return A reference to the element.
   */
  T& at(int Row, int Col){
    if(Row < 0 || Row >= height || Col < 0 || Col >= width){
      LogError("Matrix.h", "Matrix::at(int, int)", "Index is out of range.", {DEBUG_VAR(Row), DEBUG_VAR(Col), DEBUG_VAR(height), DEBUG_VAR(width)});
      return values[0][0];
    }
    return values[Row][Col];
  }

  /**
   * @brief Returns a reference to the element.
   *
   * @param Row Row index.
   * @param Col Column index.
   * @return A reference to the element.
   */
  const T& at(int Row, int Col) const{
    if(Row < 0 || Row >= height || Col < 0 || Col >= width){
      LogError("Matrix.h", "Matrix::at(int, int)", "Index is out of range.", {DEBUG_VAR(Row), DEBUG_VAR(Col), DEBUG_VAR(height), DEBUG_VAR(width)});
      return values[0][0];
    }
    return values[Row][Col];
  }

  /**
   * @brief Accesses an element by its indices.
   *
   * @param Row Row index.
   * @param Col Column index.
   * @return Reference to the element.
   */
  T& operator() (int Row, int Col){
    return at(Row, Col);
  }

  /**
   * @brief Accesses an element by its indices.
   *
   * @param Row Row index.
   * @param Col Column index.
   * @return Reference to the element.
   */
  const T& operator() (int Row, int Col) const{
    return at(Row, Col);
  }

  /**
   * @brief Returns a row as a vector.
   *
   * @param Row Row index.
   * @return A row as a vector.
   */
  vector<T> row(int Row) const{
    if(Row < 0 || Row >= height){
      LogError("Matrix.h", "Matrix::row(int)", "Index is out of range.", {DEBUG_VAR(Row), DEBUG_VAR(height)});
      return vector<T>();
    }
    return values[Row];
  }

  /**
   * @brief Returns a column as a vector.
   *
   * @param Col Column index.
   * @return A column as a vector.
   */
  vector<T> column(int Col) const{
    vector<T> Out;
    if(Col < 0 || Col >= width){
      LogError("Matrix.h", "Matrix::column(int)", "Index is out of range.", {DEBUG_VAR(Col), DEBUG_VAR(width)});
      return Out;
    }
    for(int Row = 0; Row < height; Row++)
      Out.push_back(values[Row][Col]);
    return Out;
  }

  /**
   * @brief Swaps two rows.
   *
   * @param Row1 Row1 (`int`).
   * @param Row2 Row2 (`int`).
   */
  void swapRows(int Row1, int Row2){
    if(Row1 < 0 || Row1 >= height || Row2 < 0 || Row2 >= height){
      LogError("Matrix.h", "Matrix::swapRows(int, int)", "Index is out of range.", {DEBUG_VAR(Row1), DEBUG_VAR(Row2), DEBUG_VAR(height)});
      return;
    }
    swap(values[Row1], values[Row2]);
  }

  // --- Scalar operators ---
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator+ (const T& Other) const{
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] += Other;
    return Result;
  }

  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator- (const T& Other) const{
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] -= Other;
    return Result;
  }

  /**
   * @brief Computes `this * Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator* (const T& Other) const{
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] *= Other;
    return Result;
  }

  /**
   * @brief Computes `this / Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator/ (const T& Other) const{
    if(Other == 0){
      LogError("Matrix.h", "Matrix::operator/(T)", "Detected division by zero.", {DEBUG_VAR(Other)});
      return *this;
    }
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] /= Other;
    return Result;
  }

  /**
   * @brief Computes `-this`.
   *
   * @return The result of the operation.
   */
  Matrix operator- () const{
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] = -Result.values[Row][Col];
    return Result;
  }

  // --- Matrix operators ---
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator+ (const Matrix& Other) const{
    if(width != Other.width || height != Other.height){
      LogError("Matrix.h", "Matrix::operator+(Matrix)", "The matrixes have different sizes.", {DEBUG_VAR(height), DEBUG_VAR(width), MakeVar("Other.height", Other.height), MakeVar("Other.width", Other.width)});
      return *this;
    }
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] += Other.values[Row][Col];
    return Result;
  }

  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator- (const Matrix& Other) const{
    if(width != Other.width || height != Other.height){
      LogError("Matrix.h", "Matrix::operator-(Matrix)", "The matrixes have different sizes.", {DEBUG_VAR(height), DEBUG_VAR(width), MakeVar("Other.height", Other.height), MakeVar("Other.width", Other.width)});
      return *this;
    }
    Matrix Result = *this;
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Row][Col] -= Other.values[Row][Col];
    return Result;
  }

  /**
   * @brief Computes `this * Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Matrix operator* (const Matrix& Other) const{
    if(width != Other.height){
      LogError("Matrix.h", "Matrix::operator*(Matrix)", "The matrixes don't have common edge.", {DEBUG_VAR(height), DEBUG_VAR(width), MakeVar("Other.height", Other.height), MakeVar("Other.width", Other.width)});
      return *this;
    }
    Matrix Result(static_cast<int>(height), static_cast<int>(Other.width));
    for(int Row = 0; Row < height; Row++)
      for(int Common = 0; Common < width; Common++)
        for(int Col = 0; Col < Other.width; Col++)
          Result.values[Row][Col] += values[Row][Common] * Other.values[Common][Col];
    return Result;
  }

  /**
   * @brief Computes `this * Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  vector<T> operator* (const vector<T>& Other) const{
    if(int(Other.size()) != int(width)){
      LogError("Matrix.h", "Matrix::operator*(vector<T>)", "The vector size does not match the matrix width.", {DEBUG_VAR(width), MakeVar("Other.size()", Other.size())});
      return vector<T>();
    }
    vector<T> Result(int(height), T(0));
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result[Row] += values[Row][Col] * Other[Col];
    return Result;
  }

  /**
   * @brief Computes `this += Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Matrix& operator+= (const Matrix& Other){ return *this = *this + Other; }
  /**
   * @brief Computes `this -= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Matrix& operator-= (const Matrix& Other){ return *this = *this - Other; }
  /**
   * @brief Computes `this *= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Matrix& operator*= (const Matrix& Other){ return *this = *this * Other; }
  /**
   * @brief Computes `this *= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Matrix& operator*= (const T& Other){ return *this = *this * Other; }

  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Matrix& Other) const{
    return height == Other.height && width == Other.width && values == Other.values;
  }

  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Matrix& Other) const{
    return !(*this == Other);
  }

  // --- Properties ---
  /**
   * @brief Returns the transposed matrix.
   *
   * @return The transposed matrix.
   */
  Matrix transpose() const{
    Matrix Result(static_cast<int>(width), static_cast<int>(height));
    for(int Row = 0; Row < height; Row++)
      for(int Col = 0; Col < width; Col++)
        Result.values[Col][Row] = values[Row][Col];
    return Result;
  }

  /**
   * @brief Returns the sum of the diagonal.
   *
   * @return The sum of the diagonal.
   */
  T trace() const{
    if(height != width){
      LogError("Matrix.h", "Matrix::trace()", "The matrix is not square.", {DEBUG_VAR(height), DEBUG_VAR(width)});
      return 0;
    }
    T Out = 0;
    for(int I = 0; I < height; I++)
      Out += values[I][I];
    return Out;
  }

  /**
   * @brief Returns the determinant (square matrices).
   *
   * @return The determinant (square matrices).
   */
  T determinant() const{
    if(height != width){
      LogError("Matrix.h", "Matrix::determinant()", "The matrix is not square.", {DEBUG_VAR(height), DEBUG_VAR(width)});
      return 0;
    }
    int N = (int)height;
    vector<vector<T>> A = values;
    bool Flip = false;
    T Prev = 1;
    for(int K = 0; K < N - 1; K++){
      int Best = K;
      for(int I = K + 1; I < N; I++)
        if(Abs(A[I][K]) > Abs(A[Best][K]))
          Best = I;
      if(A[Best][K] == 0)
        return 0;
      if(Best != K){
        swap(A[K], A[Best]);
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

  // --- Solving ---
  /**
   * @brief Returns the inverse. Errors on non-square and singular matrices.
   *
   * @return The inverse. Errors on non-square and singular matrices.
   */
  Matrix inverse() const{
    if(height != width){
      LogError("Matrix.h", "Matrix::inverse()", "The matrix is not square.", {DEBUG_VAR(height), DEBUG_VAR(width)});
      return *this;
    }
    int N = (int)height;
    Matrix A = *this;
    Matrix Out = identity(N);
    for(int Col = 0; Col < N; Col++){
      int Best = Col;
      for(int I = Col + 1; I < N; I++)
        if(Abs(A.values[I][Col]) > Abs(A.values[Best][Col]))
          Best = I;
      if(Abs(A.values[Best][Col]) <= T(1e-12)){
        LogError("Matrix.h", "Matrix::inverse()", "The matrix is singular.", {DEBUG_VAR(height)});
        return *this;
      }
      if(Best != Col){
        swap(A.values[Col], A.values[Best]);
        swap(Out.values[Col], Out.values[Best]);
      }
      T Pivot = A.values[Col][Col];
      for(int J = 0; J < N; J++){
        A.values[Col][J] /= Pivot;
        Out.values[Col][J] /= Pivot;
      }
      for(int I = 0; I < N; I++){
        if(I == Col)
          continue;
        T Factor = A.values[I][Col];
        if(Factor == 0)
          continue;
        for(int J = 0; J < N; J++){
          A.values[I][J] -= Factor * A.values[Col][J];
          Out.values[I][J] -= Factor * Out.values[Col][J];
        }
      }
    }
    return Out;
  }

  /**
   * @brief Solve ().
   *
   * @param Right Right hand side.
   * @return A value of type `Matrix`.
   */
  Matrix solve(const Matrix& Right) const{
    if(height != width || Right.height != height){
      LogError("Matrix.h", "Matrix::solve(Matrix)", "The system must be square and the right side must have the same height.", {DEBUG_VAR(height), DEBUG_VAR(width), MakeVar("Right.height", Right.height)});
      return Right;
    }
    int N = (int)height;
    Matrix A = *this;
    Matrix B = Right;
    for(int Col = 0; Col < N; Col++){
      int Best = Col;
      for(int I = Col + 1; I < N; I++)
        if(Abs(A.values[I][Col]) > Abs(A.values[Best][Col]))
          Best = I;
      if(Abs(A.values[Best][Col]) <= T(1e-12)){
        LogError("Matrix.h", "Matrix::solve(Matrix)", "The matrix is singular.", {DEBUG_VAR(height)});
        return Right;
      }
      swap(A.values[Col], A.values[Best]);
      swap(B.values[Col], B.values[Best]);
      for(int I = Col + 1; I < N; I++){
        T Factor = A.values[I][Col] / A.values[Col][Col];
        if(Factor == 0)
          continue;
        for(int J = Col; J < N; J++)
          A.values[I][J] -= Factor * A.values[Col][J];
        for(int J = 0; J < B.width; J++)
          B.values[I][J] -= Factor * B.values[Col][J];
      }
    }
    for(int Col = N - 1; Col >= 0; Col--)
      for(int J = 0; J < B.width; J++){
        T Sum = B.values[Col][J];
        for(int K = Col + 1; K < N; K++)
          Sum -= A.values[Col][K] * B.values[K][J];
        B.values[Col][J] = Sum / A.values[Col][Col];
      }
    return B;
  }

  /**
   * @brief Solve ().
   *
   * @param Right Right hand side.
   * @return A value of type `vector<T>`.
   */
  vector<T> solve(const vector<T>& Right) const{
    Matrix Column(static_cast<int>(Right.size()), 1);
    for(int I = 0; I < int(Right.size()); I++)
      Column.values[I][0] = Right[I];
    return solve(Column).column(0);
  }

  /**
   * @brief Returns the matrix to the power Exponent (negative uses the inverse).
   *
   * @param Exponent Exponent.
   * @return The matrix to the power Exponent (negative uses the inverse).
   */
  Matrix power(Long Exponent) const{
    if(height != width){
      LogError("Matrix.h", "Matrix::power(Long)", "The matrix is not square.", {DEBUG_VAR(height), DEBUG_VAR(width), DEBUG_VAR(Exponent)});
      return *this;
    }
    Matrix Base = *this;
    if(Exponent < 0){
      Base = inverse();
      Exponent = -Exponent;
    }
    Matrix Out = identity(int(height));
    while(Exponent > 0){
      if(Exponent & 1)
        Out = Out * Base;
      Exponent >>= 1;
      if(Exponent > 0)
        Base = Base * Base;
    }
    return Out;
  }

  // --- Input/Output operators ---
  /**
   * @brief Writes the value to the output stream.
   *
   * @param Out Output stream.
   * @param M The `M` argument.
   * @return Reference to this object.
   */
  friend ostream& operator<< (ostream& Out, const Matrix& M){
    for(int Row = 0; Row < M.height; Row++){
      for(int Col = 0; Col < M.width; Col++)
        Out << M.values[Row][Col] << (Col + 1 < M.width ? " " : "");
      Out << '\n';
    }
    return Out;
  }
};
