#pragma once
#include "../Core/Core.h"
#include "Integer.h"

// --- Basic modular arithmetic ---
/**
 * @brief Returns `Num` mod Mod, always in [0, Mod).
 *
 * @param Num First argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return `Num` mod Mod, always in [0, Mod).
 */
template<typename T>
T Modulo(T Num, T Mod){
  if(Mod <= 0){
    LogError("Modular.h", "Modulo(T, T)", "Modulus must be a positive number.", {DEBUG_VAR(Num), DEBUG_VAR(Mod)});
    return T(0);
  }
  T Out = Num % Mod;
  if(Out < 0)
    Out += Mod;
  return Out;
}

/**
 * @brief Returns (`Num1` + `Num2`) mod Mod without overflow.
 *
 * @param Num1 First argument. Accepted types: Integral.
 * @param Num2 Second argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return (`Num1` + `Num2`) mod Mod without overflow.
 */
template<typename T>
T ModAdd(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Mod - Num2 ? Num1 - (Mod - Num2) : Num1 + Num2;
}

/**
 * @brief Returns (`Num1` - `Num2`) mod Mod.
 *
 * @param Num1 First argument. Accepted types: Integral.
 * @param Num2 Second argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return (`Num1` - `Num2`) mod Mod.
 */
template<typename T>
T ModSub(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Num2 ? Num1 - Num2 : Mod - (Num2 - Num1);
}

// Exact for every type, the product is computed in 128 bits so it can not overflow.
/**
 * @brief Returns (`Num1` * `Num2`) mod Mod without overflow.
 *
 * @param Num1 First argument. Accepted types: Integral.
 * @param Num2 Second argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return (`Num1` * `Num2`) mod Mod without overflow.
 */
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

/**
 * @brief Same as ModMul.
 *
 * @param Num1 First argument. Accepted types: Integral.
 * @param Num2 Second argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return A value of type `T`.
 */
template<typename T>
T SafeModMul(T Num1, T Num2, T Mod){
  return ModMul(Num1, Num2, Mod);
}

// --- Montgomery multiplication (odd modulus, 64 bit) ---
/**
 * @brief Montgomery multiplication context for an odd 64-bit modulus.
 */
class Montgomery{
  private:
    uint64_t modulus = 1;
    uint64_t inverse = 1;
    uint64_t rSquared = 0;
    uint64_t oneForm = 0;
    bool valid = false;
    /**
     * @brief Helper function (reduce).
     *
     * @param Value Value to process.
     * @return A value of type `uint64_t`.
     */
    uint64_t reduce(unsigned __int128 Value) const{
      const uint64_t Low = uint64_t(Value) * inverse;
      const uint64_t Sub = uint64_t(((unsigned __int128)Low * modulus) >> 64);
      const uint64_t High = uint64_t(Value >> 64);
      return High >= Sub ? High - Sub : High - Sub + modulus;
    }
  public:
    // --- Constructors ---
    /**
     * @brief Constructs a default Montgomery.
     */
    Montgomery() {}
    /**
     * @brief Builds the context. Mod must be odd and greater than 1.
     *
     * @param Mod Modulus.
     */
    explicit Montgomery(Long Mod){
      if(Mod <= 1 || (Mod.raw() & 1) == 0){
        LogError("Modular.h", "Montgomery(Long)", "Modulus must be an odd number greater than 1.", {DEBUG_VAR(Mod)});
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
    /**
     * @brief Returns true if the context was built correctly.
     *
     * @return `true` if the context was built correctly.
     */
    bool isValid() const{ return valid; }
    /**
     * @brief Returns the modulus.
     *
     * @return The modulus.
     */
    Long getModulus() const{ return Long((int64_t)modulus); }
    // --- Conversions ---
    /**
     * @brief Converts to Montgomery form.
     *
     * @param Value Value to process.
     * @return A value of type `Long`.
     */
    Long toForm(Long Value) const{
      if(!valid)
        return Long(0);
      const uint64_t Reduced = uint64_t(((Value.raw() % (int64_t)modulus) + (int64_t)modulus) % (int64_t)modulus);
      return Long((int64_t)reduce((unsigned __int128)Reduced * rSquared));
    }
    /**
     * @brief Converts from Montgomery form.
     *
     * @param Value Value to process.
     * @return A value of type `Long`.
     */
    Long fromForm(Long Value) const{
      if(!valid)
        return Long(0);
      return Long((int64_t)reduce((unsigned __int128)(uint64_t)Value.raw()));
    }
    /**
     * @brief Returns 1 in Montgomery form.
     *
     * @return 1 in Montgomery form.
     */
    Long one() const{ return Long((int64_t)oneForm); }
    // --- Operations (arguments already in Montgomery form) ---
    /**
     * @brief Multiplies two numbers that are in Montgomery form.
     *
     * @param A First point or value.
     * @param B Second point or value.
     * @return A value of type `Long`.
     */
    Long multiply(Long A, Long B) const{
      if(!valid)
        return Long(0);
      return Long((int64_t)reduce((unsigned __int128)(uint64_t)A.raw() * (uint64_t)B.raw()));
    }
    // --- Operations on plain numbers ---
    /**
     * @brief Returns A * B mod Mod for plain numbers.
     *
     * @param A First point or value.
     * @param B Second point or value.
     * @return A * B mod Mod for plain numbers.
     */
    Long modMultiply(Long A, Long B) const{
      return fromForm(multiply(toForm(A), toForm(B)));
    }
    /**
     * @brief Returns Base^Exponent mod Mod for plain numbers.
     *
     * @param Base Base.
     * @param Exponent Exponent.
     * @return Base^Exponent mod Mod for plain numbers.
     */
    Long power(Long Base, Long Exponent) const{
      if(!valid){
        LogCritical("Modular.h", "Montgomery::power(Long, Long)", "The modulus is not valid.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent), DEBUG_VAR(modulus)});
        return Long(0);
      }
      if(Exponent < 0){
        LogError("Modular.h", "Montgomery::power(Long, Long)", "Exponent must not be negative.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent)});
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
/**
 * @brief Returns Base^Exponent mod Mod.
 *
 * @param Base Base. Accepted types: Integral.
 * @param Exponent Exponent. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return Base^Exponent mod Mod.
 */
template<typename T>
T ModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "ModPow(T, T, T)", "Exponent must not be negative.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent), DEBUG_VAR(Mod)});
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
/**
 * @brief Same as ModPow, but uses Montgomery multiplication when Mod is odd.
 *
 * @param Base Base. Accepted types: Integral.
 * @param Exponent Exponent. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return A value of type `T`.
 */
template<typename T>
T SafeModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "SafeModPow(T, T, T)", "Exponent must not be negative.", {DEBUG_VAR(Base), DEBUG_VAR(Exponent), DEBUG_VAR(Mod)});
    return T(0);
  }
  if(Mod > 1 && (Mod & 1) != 0){
    Montgomery Context{Long(Mod)};
    return T(Context.power(Long(Base), Long(Exponent)));
  }
  return ModPow(Base, Exponent, Mod);
}

// --- Modular inverse and division ---
/**
 * @brief Returns the inverse of `Num` modulo Mod, or 0 with an error if it does not exist.
 *
 * @param Num First argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return The inverse of `Num` modulo Mod, or 0 with an error if it does not exist.
 */
template<typename T>
T ModInverse(T Num, T Mod){
  if(Mod <= 0){
    LogError("Modular.h", "ModInverse(T, T)", "Modulus must be a positive number.", {DEBUG_VAR(Num), DEBUG_VAR(Mod)});
    return T(0);
  }
  Num = Modulo(Num, Mod);
  pair<Long, Long> Coefficients = ExtendedGcd(Long(Num), Long(Mod));
  const Long Common = Long(Num) * Coefficients.first + Long(Mod) * Coefficients.second;
  if(Common != 1){
    LogError("Modular.h", "ModInverse(T, T)", "The number has no inverse for this modulus.", {DEBUG_VAR(Num), DEBUG_VAR(Mod)});
    return T(0);
  }
  return Modulo(T(Coefficients.first), Mod);
}

/**
 * @brief Returns `Num1` / `Num2` mod Mod. `Num2` must be invertible.
 *
 * @param Num1 First argument. Accepted types: Integral.
 * @param Num2 Second argument. Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return `Num1` / `Num2` mod Mod. `Num2` must be invertible.
 */
template<typename T>
T ModDiv(T Num1, T Num2, T Mod){
  return ModMul(Num1, ModInverse(Num2, Mod), Mod);
}
