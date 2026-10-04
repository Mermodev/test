#pragma once
#include "../Core/Core.h"
#include "Integer.h"

// --- Basic modular arithmetic ---
template<typename T>
T Modulo(T Num, T Mod){
  if(Mod <= 0){
    LogError("Modular.h", "Modulo(T, T)", "Modulus must be a positive number.");
    return T(0);
  }
  T Out = Num % Mod;
  if(Out < 0)
    Out += Mod;
  return Out;
}

template<typename T>
T ModAdd(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Mod - Num2 ? Num1 - (Mod - Num2) : Num1 + Num2;
}

template<typename T>
T ModSub(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Num2 ? Num1 - Num2 : Mod - (Num2 - Num1);
}

// Exact for every type, the product is computed in 128 bits so it can not overflow.
template<typename T>
T ModMul(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  using Raw = decltype(Num1.raw());
  if constexpr(sizeof(Raw) < 8)
    return T(Raw(uint64_t(Num1.raw()) * uint64_t(Num2.raw()) % uint64_t(Mod.raw())));
  else
    return T(Raw((unsigned __int128)(uint64_t)Num1.raw() * (uint64_t)Num2.raw() % (uint64_t)Mod.raw()));
}

template<typename T>
T SafeModMul(T Num1, T Num2, T Mod){
  return ModMul(Num1, Num2, Mod);
}

// --- Montgomery multiplication (odd modulus, 64 bit) ---
class Montgomery{
  private:
    uint64_t modulus = 1;
    uint64_t inverse = 1;
    uint64_t rSquared = 0;
    uint64_t oneForm = 0;
    bool valid = false;
    uint64_t reduce(unsigned __int128 Value) const{
      const uint64_t Low = uint64_t(Value) * inverse;
      const uint64_t Sub = uint64_t(((unsigned __int128)Low * modulus) >> 64);
      const uint64_t High = uint64_t(Value >> 64);
      return High >= Sub ? High - Sub : High - Sub + modulus;
    }
  public:
    // --- Constructors ---
    Montgomery() {}
    explicit Montgomery(Long Mod){
      if(Mod <= 1 || (Mod.raw() & 1) == 0){
        LogError("Montgomery.h", "Montgomery(Long)", "Modulus must be an odd number greater than 1.");
        return;
      }
      modulus = uint64_t(Mod.raw());
      inverse = modulus;
      for(int i = 0; i < 5; i++)
        inverse *= 2 - modulus * inverse;
      const uint64_t R = uint64_t(((unsigned __int128)1 << 64) % modulus);
      rSquared = uint64_t((unsigned __int128)R * R % modulus);
      oneForm = R;
      valid = true;
    }
    // --- Accessors ---
    bool isValid() const{ return valid; }
    Long getModulus() const{ return Long((int64_t)modulus); }
    // --- Conversions ---
    Long toForm(Long Value) const{
      if(!valid)
        return Long(0);
      const uint64_t Reduced = uint64_t(((Value.raw() % (int64_t)modulus) + (int64_t)modulus) % (int64_t)modulus);
      return Long((int64_t)reduce((unsigned __int128)Reduced * rSquared));
    }
    Long fromForm(Long Value) const{
      if(!valid)
        return Long(0);
      return Long((int64_t)reduce((unsigned __int128)(uint64_t)Value.raw()));
    }
    Long one() const{ return Long((int64_t)oneForm); }
    // --- Operations (arguments already in Montgomery form) ---
    Long multiply(Long A, Long B) const{
      if(!valid)
        return Long(0);
      return Long((int64_t)reduce((unsigned __int128)(uint64_t)A.raw() * (uint64_t)B.raw()));
    }
    // --- Operations on plain numbers ---
    Long modMultiply(Long A, Long B) const{
      return fromForm(multiply(toForm(A), toForm(B)));
    }
    Long power(Long Base, Long Exponent) const{
      if(!valid){
        LogError("Montgomery.h", "Montgomery::power(Long, Long)", "The modulus is not valid.");
        return Long(0);
      }
      if(Exponent < 0){
        LogError("Montgomery.h", "Montgomery::power(Long, Long)", "Exponent must not be negative.");
        return Long(0);
      }
      Long Out = one();
      Long Current = toForm(Base);
      while(Exponent > 0){
        if(Exponent & 1)
          Out = multiply(Out, Current);
        Current = multiply(Current, Current);
        Exponent >>= 1;
      }
      return fromForm(Out);
    }
};

// --- Modular power ---
template<typename T>
T ModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "ModPow(T, T, T)", "Exponent must not be negative.");
    return T(0);
  }
  T Out = Modulo(T(1), Mod);
  Base = Modulo(Base, Mod);
  while(Exponent > 0){
    if(Exponent & 1)
      Out = ModMul(Out, Base, Mod);
    Base = ModMul(Base, Base, Mod);
    Exponent >>= 1;
  }
  return Out;
}

// Uses Montgomery multiplication when the modulus is odd.
template<typename T>
T SafeModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "SafeModPow(T, T, T)", "Exponent must not be negative.");
    return T(0);
  }
  if(Mod > 1 && (Mod & 1) != 0){
    Montgomery Context{Long(Mod)};
    return T(Context.power(Long(Base), Long(Exponent)));
  }
  return ModPow(Base, Exponent, Mod);
}

// --- Modular inverse and division ---
template<typename T>
T ModInverse(T Num, T Mod){
  if(Mod <= 0){
    LogError("Modular.h", "ModInverse(T, T)", "Modulus must be a positive number.");
    return T(0);
  }
  Num = Modulo(Num, Mod);
  pair<Long, Long> Coefficients = ExtendedGcd(Long(Num), Long(Mod));
  const Long Common = Long(Num) * Coefficients.first + Long(Mod) * Coefficients.second;
  if(Common != 1){
    LogError("Modular.h", "ModInverse(T, T)", "The number has no inverse for this modulus.");
    return T(0);
  }
  return Modulo(T(Coefficients.first), Mod);
}

template<typename T>
T ModDiv(T Num1, T Num2, T Mod){
  return ModMul(Num1, ModInverse(Num2, Mod), Mod);
}
