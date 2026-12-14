#pragma once
#include "Type.h"
#include "Constants.h"
#include "Number.h"

// --- Angle units ---
/**
 * @brief Angle holding both units. Fields: `radians`, `numeric` (degrees). Created with `MakeDegree` or `FromRadians`.
 */
struct Degree{
  Double radians;
  Double numeric;
};

/**
 * @brief Returns a Degree built from degrees.
 *
 * @param Numeric Angle in degrees.
 * @return A Degree built from degrees.
 */
inline Degree MakeDegree(Double Numeric){
  Degree Out;
  Out.numeric = Numeric;
  Out.radians = Numeric * Pi / 180.0;
  return Out;
}

/**
 * @brief Returns a Degree built from radians.
 *
 * @param Radians Angle in radians.
 * @return A Degree built from radians.
 */
inline Degree FromRadians(Double Radians){
  Degree Out;
  Out.radians = Radians;
  Out.numeric = Radians * 180.0 / Pi;
  return Out;
}

// --- Helpers ---
/**
 * @brief Helper function (trig abs).
 *
 * @param X X coordinate or value.
 * @return A value of type `Double`.
 */
inline Double TrigAbs(Double X){
  return X < 0 ? -X : X;
}

/**
 * @brief Helper function (make nan).
 *
 * @return A value of type `Double`.
 */
inline Double MakeNan(){
  return Double(std::numeric_limits<double>::quiet_NaN());
}

/**
 * @brief Helper function (make inf).
 *
 * @return A value of type `Double`.
 */
inline Double MakeInf(){
  Double Big = 1e308;
  return Big * 10.0;
}

// --- Angle reduction ---
/**
 * @brief Returns the angle moved into [-Pi, Pi].
 *
 * @param X Angle in radians.
 * @return The angle moved into [-Pi, Pi].
 */
inline Double ReduceAngle(Double X){
  if(X != X || TrigAbs(X) > 9e18){
    LogError("Trigonometry.h", "ReduceAngle(Double)", "Detected invalid or too large angle.", {DEBUG_VAR(X)});
    return MakeNan();
  }
  Long K = Long(X / TwoPi);
  X -= Double(K) * TwoPi;
  if(X > Pi)
    X -= TwoPi;
  if(X < -Pi)
    X += TwoPi;
  return X;
}

// --- Roots, exponentials and logarithms ---
/**
 * @brief Returns the square root. Argument must not be negative.
 *
 * @param X First argument.
 * @return The square root. Argument must not be negative.
 */
inline Double Sqrt(Double X){
  if(X != X || X < 0){
    LogError("Trigonometry.h", "Sqrt(Double)", "Detected negative or invalid value while computing square root.", {DEBUG_VAR(X)});
    return MakeNan();
  }
  if(X == 0)
    return 0;
  Double G = X > 1 ? X : 1;
  for(Integer I = 0; I < 2000; I++){
    Double Next = 0.5 * (G + X / G);
    if(Next >= G)
      break;
    G = Next;
  }
  return G;
}

/**
 * @brief Returns e to the power `X`.
 *
 * @param X First argument.
 * @return E to the power `X`.
 */
inline Double Exp(Double X){
  if(X != X)
    return X;
  if(X > 709.78){
    LogError("Trigonometry.h", "Exp(Double)", "Detected overflow while computing exponent.", {DEBUG_VAR(X)});
    return MakeInf();
  }
  if(X < -745.0){
    LogWarning("Trigonometry.h", "Exp(Double)", "Detected underflow while computing exponent.", {DEBUG_VAR(X)});
    return 0;
  }
  Long K = Long(X / Ln2 + (X < 0 ? -0.5 : 0.5));
  Double R = X - Double(K) * Ln2;
  Double Term = 1;
  Double Sum = 1;
  for(Integer I = 1; I <= 20; I++){
    Term *= R / Double(I);
    Sum += Term;
  }
  if(K > 0){
    for(Long I = 0; I < K; I++)
      Sum *= 2.0;
  }
  else{
    for(Long I = 0; I < -K; I++)
      Sum *= 0.5;
  }
  return Sum;
}

/**
 * @brief Returns the natural logarithm. Argument must be positive.
 *
 * @param X First argument.
 * @return The natural logarithm. Argument must be positive.
 */
inline Double Log(Double X){
  if(X != X || X < 0){
    LogError("Trigonometry.h", "Log(Double)", "Detected negative or invalid value while computing logarithm.", {DEBUG_VAR(X)});
    return MakeNan();
  }
  if(X == 0){
    LogError("Trigonometry.h", "Log(Double)", "Detected zero while computing logarithm.", {DEBUG_VAR(X)});
    return -MakeInf();
  }
  Long K = 0;
  while(X >= 2.0){
    X *= 0.5;
    K++;
  }
  while(X < 1.0){
    X *= 2.0;
    K--;
  }
  if(X > 1.41421356237309504880){
    X *= 0.5;
    K++;
  }
  Double Z = (X - 1.0) / (X + 1.0);
  Double Z2 = Z * Z;
  Double Power = Z;
  Double Sum = Z;
  for(Integer I = 1; I <= 24; I++){
    Power *= Z2;
    Sum += Power / Double(2 * I + 1);
  }
  return 2.0 * Sum + Double(K) * Ln2;
}

// --- Trigonometric functions ---
/**
 * @brief Returns the sine.
 *
 * @param X First argument.
 * @return The sine.
 */
inline Double Sin(Double X){
  X = ReduceAngle(X);
  if(X > HalfPi)
    X = Pi - X;
  else if(X < -HalfPi)
    X = -Pi - X;
  Double X2 = X * X;
  Double Term = X;
  Double Sum = X;
  for(Integer I = 1; I <= 12; I++){
    Term *= -X2 / (Double(2 * I) * Double(2 * I + 1));
    Sum += Term;
  }
  return Sum;
}

/**
 * @brief Returns the cosine.
 *
 * @param X First argument.
 * @return The cosine.
 */
inline Double Cos(Double X){
  X = TrigAbs(ReduceAngle(X));
  Double Sign = 1;
  if(X > HalfPi){
    X = Pi - X;
    Sign = -1;
  }
  Double X2 = X * X;
  Double Term = 1;
  Double Sum = 1;
  for(Integer I = 1; I <= 12; I++){
    Term *= -X2 / (Double(2 * I - 1) * Double(2 * I));
    Sum += Term;
  }
  return Sign * Sum;
}

/**
 * @brief Returns the tangent.
 *
 * @param X First argument.
 * @return The tangent.
 */
inline Double Tan(Double X){
  Double Cosine = Cos(X);
  if(Abs(Cosine) <= Epsilon)
    LogWarning("Trigonometry.h", "Tan(Double)", "Detected an angle next to an odd multiple of Pi / 2, the result is huge.", {DEBUG_VAR(X), DEBUG_VAR(Cosine)});
  return Sin(X) / Cosine;
}

/**
 * @brief Returns the secant.
 *
 * @param X First argument.
 * @return The secant.
 */
inline Double Sec(Double X){
  Double Cosine = Cos(X);
  if(Abs(Cosine) <= Epsilon)
    LogWarning("Trigonometry.h", "Sec(Double)", "Detected an angle next to an odd multiple of Pi / 2, the result is huge.", {DEBUG_VAR(X), DEBUG_VAR(Cosine)});
  return 1.0 / Cosine;
}

/**
 * @brief Returns the cosecant.
 *
 * @param X First argument.
 * @return The cosecant.
 */
inline Double Csc(Double X){
  Double Sine = Sin(X);
  if(Abs(Sine) <= Epsilon)
    LogWarning("Trigonometry.h", "Csc(Double)", "Detected an angle next to a multiple of Pi, the result is huge.", {DEBUG_VAR(X), DEBUG_VAR(Sine)});
  return 1.0 / Sine;
}

/**
 * @brief Returns the cotangent.
 *
 * @param X First argument.
 * @return The cotangent.
 */
inline Double Cot(Double X){
  Double Sine = Sin(X);
  if(Abs(Sine) <= Epsilon)
    LogWarning("Trigonometry.h", "Cot(Double)", "Detected an angle next to a multiple of Pi, the result is huge.", {DEBUG_VAR(X), DEBUG_VAR(Sine)});
  return Cos(X) / Sine;
}

/**
 * @brief Returns the sine.
 *
 * @param In First argument.
 * @return The sine.
 */
inline Double Sin(const Degree& In){
  return Sin(In.radians);
}

/**
 * @brief Returns the cosine.
 *
 * @param In First argument.
 * @return The cosine.
 */
inline Double Cos(const Degree& In){
  return Cos(In.radians);
}

/**
 * @brief Returns the tangent.
 *
 * @param In First argument.
 * @return The tangent.
 */
inline Double Tan(const Degree& In){
  return Tan(In.radians);
}

/**
 * @brief Returns the secant.
 *
 * @param In First argument.
 * @return The secant.
 */
inline Double Sec(const Degree& In){
  return Sec(In.radians);
}

/**
 * @brief Returns the cosecant.
 *
 * @param In First argument.
 * @return The cosecant.
 */
inline Double Csc(const Degree& In){
  return Csc(In.radians);
}

/**
 * @brief Returns the cotangent.
 *
 * @param In First argument.
 * @return The cotangent.
 */
inline Double Cot(const Degree& In){
  return Cot(In.radians);
}

// --- Inverse trigonometric functions ---
/**
 * @brief Returns the arc tangent in radians.
 *
 * @param X First argument.
 * @return The arc tangent in radians.
 */
inline Double Atan(Double X){
  if(X != X)
    return X;
  Double Sign = 1;
  if(X < 0){
    X = -X;
    Sign = -1;
  }
  bool Inverted = false;
  if(X > 1){
    X = 1.0 / X;
    Inverted = true;
  }
  Double Offset = 0;
  if(X > TanTwelfthPi){
    X = (X * Sqrt3 - 1.0) / (Sqrt3 + X);
    Offset = SixthPi;
  }
  Double X2 = X * X;
  Double Power = X;
  Double Sum = X;
  for(Integer I = 1; I <= 16; I++){
    Power *= -X2;
    Sum += Power / Double(2 * I + 1);
  }
  Double Out = Offset + Sum;
  if(Inverted)
    Out = HalfPi - Out;
  return Sign * Out;
}

/**
 * @brief Returns the angle of the point (X, Y) in range [-Pi, Pi].
 *
 * @param Y Y coordinate or value.
 * @param X X coordinate or value.
 * @return The angle of the point (X, Y) in range [-Pi, Pi].
 */
inline Double Atan2(Double Y, Double X){
  if(X > 0)
    return Atan(Y / X);
  if(X < 0){
    if(Y >= 0)
      return Atan(Y / X) + Pi;
    return Atan(Y / X) - Pi;
  }
  if(Y > 0)
    return HalfPi;
  if(Y < 0)
    return -HalfPi;
  LogWarning("Trigonometry.h", "Atan2(Double, Double)", "Both arguments are zero, the angle is undefined and 0 is returned.", {DEBUG_VAR(Y), DEBUG_VAR(X)});
  return 0;
}

/**
 * @brief Returns the arc sine in radians. Argument must be in [-1, 1].
 *
 * @param X First argument.
 * @return The arc sine in radians. Argument must be in [-1, 1].
 */
inline Double Asin(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Asin(Double)", "Argument must be in range [-1, 1].", {DEBUG_VAR(X)});
    return MakeNan();
  }
  return Atan2(X, Sqrt(1.0 - X * X));
}

/**
 * @brief Returns the arc cosine in radians. Argument must be in [-1, 1].
 *
 * @param X First argument.
 * @return The arc cosine in radians. Argument must be in [-1, 1].
 */
inline Double Acos(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Acos(Double)", "Argument must be in range [-1, 1].", {DEBUG_VAR(X)});
    return MakeNan();
  }
  return Atan2(Sqrt(1.0 - X * X), X);
}

// --- Hyperbolic functions ---
/**
 * @brief Returns the hyperbolic sine.
 *
 * @param X First argument.
 * @return The hyperbolic sine.
 */
inline Double Sinh(Double X){
  if(TrigAbs(X) < 1e-4)
    return X + X * X * X / 6.0;
  return 0.5 * (Exp(X) - Exp(-X));
}

/**
 * @brief Returns the hyperbolic cosine.
 *
 * @param X First argument.
 * @return The hyperbolic cosine.
 */
inline Double Cosh(Double X){
  return 0.5 * (Exp(X) + Exp(-X));
}

/**
 * @brief Returns the hyperbolic tangent.
 *
 * @param X First argument.
 * @return The hyperbolic tangent.
 */
inline Double Tanh(Double X){
  if(X > 20.0)
    return 1.0;
  if(X < -20.0)
    return -1.0;
  if(TrigAbs(X) < 1e-4)
    return X - X * X * X / 3.0;
  Double A = Exp(X);
  Double B = Exp(-X);
  return (A - B) / (A + B);
}

/**
 * @brief Returns the inverse hyperbolic sine.
 *
 * @param X First argument.
 * @return The inverse hyperbolic sine.
 */
inline Double Asinh(Double X){
  if(TrigAbs(X) < 1e-4)
    return X - X * X * X / 6.0;
  Double Sign = 1;
  if(X < 0){
    X = -X;
    Sign = -1;
  }
  return Sign * Log(X + Sqrt(X * X + 1.0));
}

/**
 * @brief Returns the inverse hyperbolic cosine. Argument must be at least 1.
 *
 * @param X First argument.
 * @return The inverse hyperbolic cosine. Argument must be at least 1.
 */
inline Double Acosh(Double X){
  if(X != X || X < 1.0){
    LogError("Trigonometry.h", "Acosh(Double)", "Argument must be at least 1.", {DEBUG_VAR(X)});
    return MakeNan();
  }
  return Log(X + Sqrt(X * X - 1.0));
}

/**
 * @brief Returns the inverse hyperbolic tangent. Argument must be in (-1, 1).
 *
 * @param X First argument.
 * @return The inverse hyperbolic tangent. Argument must be in (-1, 1).
 */
inline Double Atanh(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Argument must be in range [-1, 1].", {DEBUG_VAR(X)});
    return MakeNan();
  }
  if(X == 1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Detected overflow at positive boundary.", {DEBUG_VAR(X)});
    return MakeInf();
  }
  if(X == -1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Detected underflow at negative boundary.", {DEBUG_VAR(X)});
    return -MakeInf();
  }
  if(TrigAbs(X) < 1e-4)
    return X + X * X * X / 3.0;
  return 0.5 * Log((1.0 + X) / (1.0 - X));
}

// --- Extra functions ---
/**
 * @brief Returns sqrt(X*X + Y*Y) without overflow.
 *
 * @param X X coordinate or value.
 * @param Y Y coordinate or value.
 * @return Sqrt(X*X + Y*Y) without overflow.
 */
inline Double Hypot(Double X, Double Y){
  X = TrigAbs(X);
  Y = TrigAbs(Y);
  if(X < Y){
    Double Temp = X;
    X = Y;
    Y = Temp;
  }
  if(X == 0)
    return 0;
  Double Ratio = Y / X;
  return X * Sqrt(1.0 + Ratio * Ratio);
}

/**
 * @brief Returns the base 2 logarithm.
 *
 * @param X First argument.
 * @return The base 2 logarithm.
 */
inline Double Log2(Double X){
  return Log(X) * InvLn2;
}

/**
 * @brief Returns the base 10 logarithm.
 *
 * @param X First argument.
 * @return The base 10 logarithm.
 */
inline Double Log10(Double X){
  return Log(X) * InvLn10;
}

/**
 * @brief Returns Base to the power Exponent. Negative base needs an integer exponent.
 *
 * @param Base Base.
 * @param Exponent Exponent.
 * @return Base to the power Exponent. Negative base needs an integer exponent.
 */
inline Double Pow(Double Base, Double Exponent){
  if(Exponent == 0)
    return 1;
  if(Base == 0){
    if(Exponent < 0){
      LogError("Trigonometry.h", "Pow(Double, Double)", "Zero cannot be raised to a negative power.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent)});
      return MakeInf();
    }
    return 0;
  }
  if(Base < 0){
    if(Exponent == Floor(Exponent) && TrigAbs(Exponent) < 9e15){
      Double Magnitude = Exp(Exponent * Log(-Base));
      return (Long(Exponent) % 2 == 0) ? Magnitude : -Magnitude;
    }
    LogError("Trigonometry.h", "Pow(Double, Double)", "Negative base requires an integer exponent.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent)});
    return MakeNan();
  }
  return Exp(Exponent * Log(Base));
}
