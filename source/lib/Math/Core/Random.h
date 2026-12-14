#pragma once
#include <random>
#include <chrono>
#include "Type.h"
#include "Constants.h"
#include "Number.h"
#include "Trigonometry.h"

/**
 * @brief Seedable generator (xoshiro256++ mixed with mt19937_64 and a final scramble). Works on all five number types.
 */
class Random{
  private:
    // --- Generator state ---
    uint64_t state[4];
    mt19937_64 twister;
    bool hasSpare = false;
    double spare = 0.0;
    // --- Generator helpers ---
    /**
     * @brief Helper function (split mix).
     *
     * @param Seed Seed value.
     * @return A value of type `uint64_t`.
     */
    static uint64_t splitMix(uint64_t& Seed){
      uint64_t Z = (Seed += 0x9E3779B97F4A7C15ULL);
      Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ULL;
      Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBULL;
      return Z ^ (Z >> 31);
    }
    /**
     * @brief Helper function (rotate left).
     *
     * @param Value Value to process.
     * @param Shift The `Shift` argument.
     * @return A value of type `uint64_t`.
     */
    static uint64_t rotateLeft(uint64_t Value, int Shift){
      return (Value << Shift) | (Value >> (64 - Shift));
    }
    /**
     * @brief Helper function (next xoshiro).
     *
     * @return A value of type `uint64_t`.
     */
    uint64_t nextXoshiro(){
      const uint64_t Result = rotateLeft(state[0] + state[3], 23) + state[0];
      const uint64_t Temp = state[1] << 17;
      state[2] ^= state[0];
      state[3] ^= state[1];
      state[1] ^= state[2];
      state[0] ^= state[3];
      state[2] ^= Temp;
      state[3] = rotateLeft(state[3], 45);
      return Result;
    }
    /**
     * @brief Helper function (require number).
     */
    template<typename T>
    static void requireNumber(){
      static_assert(NumberDetail::IsNumber<T>, "Random works only on Short, Integer, Long, Float and Double.");
    }
    /**
     * @brief Helper function (weight to double).
     *
     * @param Weight The `Weight` argument.
     * @return A value of type `double`.
     */
    template<typename W>
    static double weightToDouble(const W& Weight){
      if constexpr(NumberDetail::IsNumber<W>)
        return static_cast<double>(Weight.raw());
      else
        return static_cast<double>(Weight);
    }
  public:
    // --- Constructors and seeding ---
    /**
     * @brief Seeds from the system.
     */
    Random(){
      seed(static_cast<uint64_t>(std::random_device{}()) ^ (static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()) << 1));
    }
    /**
     * @brief Seeds deterministically.
     *
     * @param _seed Seed value.
     */
    explicit Random(uint64_t _seed){
      seed(_seed);
    }
    /**
     * @brief Reseeds the generator.
     *
     * @param Seed Seed value.
     */
    void seed(uint64_t Seed){
      uint64_t Sequence = Seed;
      for(int i = 0; i < 4; i++)
        state[i] = splitMix(Sequence);
      twister.seed(splitMix(Sequence));
      hasSpare = false;
    }
    // --- Raw bits (xoshiro256++ and mt19937_64 mixed together, then scrambled) ---
    /**
     * @brief Returns 64 random bits.
     *
     * @return 64 random bits.
     */
    uint64_t bits(){
      uint64_t Out = nextXoshiro() + rotateLeft(twister(), 29);
      Out ^= Out >> 32;
      Out *= 0xD6E8FEB86659FD93ULL;
      Out ^= Out >> 29;
      Out = rotateLeft(Out, 17) * 0x9FB21C651E98DF25ULL;
      return Out ^ (Out >> 32);
    }
    // --- Unit values ---
    /**
     * @brief Returns a double in [0, 1).
     *
     * @return A double in [0, 1).
     */
    double nextUnit(){
      return static_cast<double>(bits() >> 11) * (1.0 / 9007199254740992.0);
    }
    /**
     * @brief Returns a random bool.
     *
     * @return A random bool.
     */
    bool nextBool(){
      return (bits() >> 63) != 0;
    }
    /**
     * @brief Returns true with the given probability in [0, 1].
     *
     * @param Probability Probability in [0, 1].
     * @return True with the given probability in [0, 1].
     */
    bool chance(Double Probability){
      if(Probability < 0 || Probability > 1){
        LogError("Random.h", "Random::chance", "Probability must be in range [0, 1].", {DEBUG_VAR(Probability)});
        return false;
      }
      return nextUnit() < Probability.raw();
    }
    // --- Whole range of a type (floating types give [0, 1)) ---
    /**
     * @brief Returns a random value of T: full range for integral types, [0, 1) for floating types.
     *
     * @return A random value of T: full range for integral types, [0, 1) for floating types.
     */
    template<typename T>
    T next(){
      requireNumber<T>();
      if constexpr(T::isInteger)
        return T(static_cast<decltype(T().raw())>(bits()));
      else if constexpr(sizeof(decltype(T().raw())) == 4)
        return T(static_cast<float>(bits() >> 40) * (1.0f / 16777216.0f));
      else
        return T(nextUnit());
    }
    // --- Uniform range (integers: [A, B], floating types: [A, B)) ---
    /**
     * @brief Returns a uniform value in [A, B] (integral, unbiased) or [A, B) (floating).
     *
     * @param A First point or value. Accepted types: Number.
     * @param B Second point or value. Accepted types: Number.
     * @return A uniform value in [A, B] (integral, unbiased) or [A, B) (floating).
     */
    template<typename T>
    T range(const T& A, const T& B){
      requireNumber<T>();
      if(A > B){
        LogError("Random.h", "Random::range(T, T)", "Low bound is greater than high bound.", {DEBUG_VAR(A), DEBUG_VAR(B)});
        return A;
      }
      if constexpr(T::isInteger){
        const int64_t Low = static_cast<int64_t>(A.raw());
        const uint64_t Span = static_cast<uint64_t>(static_cast<int64_t>(B.raw())) - static_cast<uint64_t>(Low) + 1;
        if(Span == 0)
          return T(static_cast<decltype(T().raw())>(bits()));
        __uint128_t Product = static_cast<__uint128_t>(bits()) * Span;
        uint64_t Low64 = static_cast<uint64_t>(Product);
        if(Low64 < Span){
          const uint64_t Threshold = (0 - Span) % Span;
          while(Low64 < Threshold){
            Product = static_cast<__uint128_t>(bits()) * Span;
            Low64 = static_cast<uint64_t>(Product);
          }
        }
        return T(static_cast<decltype(T().raw())>(static_cast<uint64_t>(Low) + static_cast<uint64_t>(Product >> 64)));
      } else {
        const double Value = static_cast<double>(A.raw()) + (static_cast<double>(B.raw()) - static_cast<double>(A.raw())) * nextUnit();
        return T(Value);
      }
    }
    // --- Normal distribution (polar Box-Muller, converted to the type, integers are rounded) ---
    /**
     * @brief Returns a standard normal double (polar Box-Muller).
     *
     * @return A standard normal double (polar Box-Muller).
     */
    double nextNormal(){
      if(hasSpare){
        hasSpare = false;
        return spare;
      }
      double U, V, S;
      do{
        U = nextUnit() * 2.0 - 1.0;
        V = nextUnit() * 2.0 - 1.0;
        S = U * U + V * V;
      } while(S >= 1.0 || S == 0.0);
      const double Factor = Sqrt(-2.0 * Log(S) / S).raw();
      spare = V * Factor;
      hasSpare = true;
      return U * Factor;
    }
    /**
     * @brief Returns a normally distributed value of the same type (integers are rounded and clamped to the type).
     *
     * @param Mean Mean of the distribution. Accepted types: Number.
     * @param StdDev Standard deviation. Accepted types: Number.
     * @return A normally distributed value of the same type (integers are rounded and clamped to the type).
     */
    template<typename T>
    T normal(const T& Mean, const T& StdDev){
      requireNumber<T>();
      if(StdDev < 0){
        LogError("Random.h", "Random::normal(T, T)", "Standard deviation must not be negative.", {DEBUG_VAR(Mean), DEBUG_VAR(StdDev)});
        return Mean;
      }
      double Value = static_cast<double>(Mean.raw()) + static_cast<double>(StdDev.raw()) * nextNormal();
      if constexpr(T::isInteger){
        Value = Round(Double(Value)).raw();
        if(Value > static_cast<double>(T::max))
          Value = static_cast<double>(T::max);
        if(Value < static_cast<double>(T::min))
          Value = static_cast<double>(T::min);
      }
      return T(Value);
    }
    /**
     * @brief Returns a normal value inside [Low, High].
     *
     * @param Mean Mean of the distribution. Accepted types: Number.
     * @param StdDev Standard deviation. Accepted types: Number.
     * @param Low Lower bound. Accepted types: Number.
     * @param High Upper bound. Accepted types: Number.
     * @return A normal value inside [Low, High].
     */
    template<typename T>
    T normalClamped(const T& Mean, const T& StdDev, const T& Low, const T& High){
      requireNumber<T>();
      if(Low > High){
        LogError("Random.h", "Random::normalClamped(T, T, T, T)", "Low bound is greater than high bound.", {DEBUG_VAR(Mean), DEBUG_VAR(StdDev), DEBUG_VAR(Low), DEBUG_VAR(High)});
        return Low;
      }
      for(int i = 0; i < 64; i++){
        const T Value = normal(Mean, StdDev);
        if(Value >= Low && Value <= High)
          return Value;
      }
      LogWarning("Random.h", "Random::normalClamped(T, T, T, T)", "No sample landed in the range after 64 tries, the last one was clamped.", {DEBUG_VAR(Mean), DEBUG_VAR(StdDev), DEBUG_VAR(Low), DEBUG_VAR(High)});
      return Clamp(normal(Mean, StdDev), Low, High);
    }
    // --- Weighted choice ---
    /**
     * @brief Returns the chosen index, -1 on error.
     *
     * @param Weights Weights of the items.
     * @return The chosen index, -1 on error.
     */
    template<typename W>
    int weightedIndex(const vector<W>& Weights){
      if(Weights.empty()){
        LogError("Random.h", "Random::weightedIndex", "Weights cannot be empty.", {MakeVar("Weights.size()", Weights.size())});
        return -1;
      }
      double Total = 0.0;
      for(const W& Weight : Weights){
        const double Value = weightToDouble(Weight);
        if(Value < 0 || Value != Value){
          LogError("Random.h", "Random::weightedIndex", "Weights must not be negative.", {MakeVar("Weights.size()", Weights.size()), DEBUG_VAR(Value), DEBUG_VAR(Total)});
          return -1;
        }
        Total += Value;
      }
      if(Total <= 0.0){
        LogError("Random.h", "Random::weightedIndex", "Total weight must be positive.", {MakeVar("Weights.size()", Weights.size()), DEBUG_VAR(Total)});
        return -1;
      }
      double Target = nextUnit() * Total;
      int Last = 0;
      for(int i = 0; i < int(Weights.size()); i++){
        const double Value = weightToDouble(Weights[i]);
        if(Value <= 0)
          continue;
        Last = i;
        if(Target < Value)
          return i;
        Target -= Value;
      }
      return Last;
    }
    /**
     * @brief Returns an element chosen by its weight.
     *
     * @param Items Input items.
     * @return An element chosen by its weight.
     */
    template<typename T, typename W>
    T weighted(const vector<pair<T, W>>& Items){
      vector<W> Weights;
      Weights.reserve(Items.size());
      for(const auto& Item : Items)
        Weights.push_back(Item.second);
      const int Index = weightedIndex(Weights);
      if(Index < 0)
        return T();
      return Items[Index].first;
    }
    // --- Containers ---
    /**
     * @brief Returns a random element.
     *
     * @param Items Input items.
     * @return A random element.
     */
    template<typename T>
    T pick(const vector<T>& Items){
      if(Items.empty()){
        LogError("Random.h", "Random::pick", "Cannot pick from an empty container.", {MakeVar("Items.size()", Items.size())});
        return T();
      }
      return Items[range(Integer(0), Integer(int(Items.size()) - 1)).raw()];
    }
    /**
     * @brief Shuffles in place.
     *
     * @param Items Input items.
     */
    template<typename T>
    void shuffle(vector<T>& Items){
      for(int i = int(Items.size()) - 1; i > 0; i--){
        const int j = range(Integer(0), Integer(i)).raw();
        swap(Items[i], Items[j]);
      }
    }
};

// --- Global generator ---
/**
 * @brief Returns the shared Random object used by the Random* functions.
 *
 * @return The shared Random object used by the Random* functions.
 */
inline Random& GlobalRandom(){
  static Random Generator;
  return Generator;
}

/**
 * @brief Seeds the global generator.
 *
 * @param Seed Seed value.
 */
inline void RandomSeed(uint64_t Seed){
  LogInfo("Random.h", "RandomSeed(uint64_t)", "The global generator was seeded.", {DEBUG_VAR(Seed)});
  GlobalRandom().seed(Seed);
}

/**
 * @brief Returns a random value of type T (see `Random::next`).
 *
 * @return A random value of type T (see `Random::next`).
 */
template<typename T>
inline T RandomValue(){
  return GlobalRandom().next<T>();
}

/**
 * @brief Returns a uniform random value between A and B.
 *
 * @param A First point or value. Accepted types: Number.
 * @param B Second point or value. Accepted types: Number.
 * @return A uniform random value between A and B.
 */
template<typename T>
inline T RandomRange(const T& A, const T& B){
  return GlobalRandom().range(A, B);
}

/**
 * @brief Returns a normal random value from the global generator.
 *
 * @param Mean Mean of the distribution. Accepted types: Number.
 * @param StdDev Standard deviation. Accepted types: Number.
 * @return A normal random value from the global generator.
 */
template<typename T>
inline T RandomNormal(const T& Mean, const T& StdDev){
  return GlobalRandom().normal(Mean, StdDev);
}

/**
 * @brief Returns a normal random value limited to [Low, High].
 *
 * @param Mean Mean of the distribution. Accepted types: Number.
 * @param StdDev Standard deviation. Accepted types: Number.
 * @param Low Lower bound. Accepted types: Number.
 * @param High Upper bound. Accepted types: Number.
 * @return A normal random value limited to [Low, High].
 */
template<typename T>
inline T RandomNormalClamped(const T& Mean, const T& StdDev, const T& Low, const T& High){
  return GlobalRandom().normalClamped(Mean, StdDev, Low, High);
}

/**
 * @brief Returns an element chosen by its weight.
 *
 * @param Items Input items.
 * @return An element chosen by its weight.
 */
template<typename T, typename W>
inline T RandomWeighted(const vector<pair<T, W>>& Items){
  return GlobalRandom().weighted(Items);
}
