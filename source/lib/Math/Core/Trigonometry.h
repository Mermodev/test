#pragma once
#include "Type.h"
#include "Constants.h"

struct Degree{
  Double Radians;
  Double Numeric;
};

inline Degree MakeDegree(Double Numeric){
  Degree Out;
  Out.Numeric = Numeric;
  Out.Radians = Numeric * Pi / 180.0;
  return Out;
}

inline Degree FromRadians(Double Radians){
  Degree Out;
  Out.Radians = Radians;
  Out.Numeric = Radians * 180.0 / Pi;
  return Out;
}

inline Double TrigAbs(Double X){
  return X < 0 ? -X : X;
}

inline Double MakeNan(){
  return Double(std::numeric_limits<double>::quiet_NaN());
}

inline Double MakeInf(){
  Double Big = 1e308;
  return Big * 10.0;
}

inline Double ReduceAngle(Double X){
  if(X != X || TrigAbs(X) > 9e18){
    LogError("Trigonometry.h", "ReduceAngle(Double)", "Detected invalid or too large angle.");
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

inline Double Sqrt(Double X){
  if(X != X || X < 0){
    LogError("Trigonometry.h", "Sqrt(Double)", "Detected negative or invalid value while computing square root.");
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

inline Double Exp(Double X){
  if(X != X)
    return X;
  if(X > 709.78){
    LogError("Trigonometry.h", "Exp(Double)", "Detected overflow while computing exponent.");
    return MakeInf();
  }
  if(X < -745.0){
    LogError("Trigonometry.h", "Exp(Double)", "Detected underflow while computing exponent.");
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

inline Double Log(Double X){
  if(X != X || X < 0){
    LogError("Trigonometry.h", "Log(Double)", "Detected negative or invalid value while computing logarithm.");
    return MakeNan();
  }
  if(X == 0){
    LogError("Trigonometry.h", "Log(Double)", "Detected zero while computing logarithm.");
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

inline Double Tan(Double X){
  return Sin(X) / Cos(X);
}

inline Double Sec(Double X){
  return 1.0 / Cos(X);
}

inline Double Csc(Double X){
  return 1.0 / Sin(X);
}

inline Double Cot(Double X){
  return Cos(X) / Sin(X);
}

inline Double Sin(const Degree& In){
  return Sin(In.Radians);
}

inline Double Cos(const Degree& In){
  return Cos(In.Radians);
}

inline Double Tan(const Degree& In){
  return Tan(In.Radians);
}

inline Double Sec(const Degree& In){
  return Sec(In.Radians);
}

inline Double Csc(const Degree& In){
  return Csc(In.Radians);
}

inline Double Cot(const Degree& In){
  return Cot(In.Radians);
}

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
  return 0;
}

inline Double Asin(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Asin(Double)", "Argument must be in range [-1, 1].");
    return MakeNan();
  }
  return Atan2(X, Sqrt(1.0 - X * X));
}

inline Double Acos(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Acos(Double)", "Argument must be in range [-1, 1].");
    return MakeNan();
  }
  return Atan2(Sqrt(1.0 - X * X), X);
}

inline Double Sinh(Double X){
  if(TrigAbs(X) < 1e-4)
    return X + X * X * X / 6.0;
  return 0.5 * (Exp(X) - Exp(-X));
}

inline Double Cosh(Double X){
  return 0.5 * (Exp(X) + Exp(-X));
}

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

inline Double Acosh(Double X){
  if(X != X || X < 1.0){
    LogError("Trigonometry.h", "Acosh(Double)", "Argument must be at least 1.");
    return MakeNan();
  }
  return Log(X + Sqrt(X * X - 1.0));
}

inline Double Atanh(Double X){
  if(X != X || X > 1.0 || X < -1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Argument must be in range [-1, 1].");
    return MakeNan();
  }
  if(X == 1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Detected overflow at positive boundary.");
    return MakeInf();
  }
  if(X == -1.0){
    LogError("Trigonometry.h", "Atanh(Double)", "Detected underflow at negative boundary.");
    return -MakeInf();
  }
  if(TrigAbs(X) < 1e-4)
    return X + X * X * X / 3.0;
  return 0.5 * Log((1.0 + X) / (1.0 - X));
}
