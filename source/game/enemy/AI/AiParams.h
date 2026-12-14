#pragma once
#include <string>
#include <vector>
#include <utility>
#include <sstream>
#include "../../../lib/Math/Math.h"

// --- Curves ---
/**
 * @brief A piecewise curve given by control points `(x, y)` with increasing `x`. Values between points are smoothstep interpolated,
 * before the first and after the last point the end value is used. Used for the enemy's HP personality curves and the meter decay rate.
 */
struct Curve{
  vector<pair<Double, Double>> points;

  /**
   * @brief Builds the curve from `x:y` pairs separated by spaces, for example `"0:0.9 40:0.6 100:0.4"`.
   *
   * @param Text The text to read.
   * @return `true` if at least one valid point was read. On failure the curve is left unchanged.
   */
  bool parse(const string& Text){
    vector<pair<Double, Double>> Read;
    istringstream Stream(Text);
    string Token;
    while(Stream >> Token){
      size_t Colon = Token.find(':');
      if(Colon == string::npos){
        LogWarning("AiParams.h", "Curve::parse(string)", "A curve point must look like x:y.", {MakeVar("token", Token)});
        return false;
      }
      string First = Token.substr(0, Colon);
      string Second = Token.substr(Colon + 1);
      char* End1 = nullptr;
      char* End2 = nullptr;
      double X = strtod(First.c_str(), &End1);
      double Y = strtod(Second.c_str(), &End2);
      if(*End1 != '\0' || *End2 != '\0'){
        LogWarning("AiParams.h", "Curve::parse(string)", "A curve point is not a number pair.", {MakeVar("token", Token)});
        return false;
      }
      Read.push_back({Double(X), Double(Y)});
    }
    if(Read.empty())
      return false;
    points = Read;
    return true;
  }

  /**
   * @brief Tells whether the control points have strictly increasing `x`.
   *
   * @return `true` if the curve is usable.
   */
  bool valid() const{
    if(points.empty())
      return false;
    for(size_t i = 1; i < points.size(); i++)
      if(!(points[i].first > points[i - 1].first))
        return false;
    return true;
  }

  /**
   * @brief Evaluates the curve.
   *
   * @param X Position on the x axis.
   * @return The interpolated value, 0 for an empty curve.
   */
  Double at(Double X) const{
    if(points.empty())
      return 0;
    if(X <= points.front().first)
      return points.front().second;
    if(X >= points.back().first)
      return points.back().second;
    for(size_t i = 1; i < points.size(); i++)
      if(X <= points[i].first){
        Double T = (X - points[i - 1].first) / (points[i].first - points[i - 1].first);
        T = T * T * (Double(3) - T * 2);
        return points[i - 1].second + (points[i].second - points[i - 1].second) * T;
      }
    return points.back().second;
  }

  /**
   * @brief Evaluates the curve with straight lines between the points instead of smoothstep. The meter decay rate uses this.
   *
   * @param X Position on the x axis.
   * @return The linearly interpolated value, 0 for an empty curve.
   */
  Double linearAt(Double X) const{
    if(points.empty())
      return 0;
    if(X <= points.front().first)
      return points.front().second;
    if(X >= points.back().first)
      return points.back().second;
    for(size_t i = 1; i < points.size(); i++)
      if(X <= points[i].first){
        Double T = (X - points[i - 1].first) / (points[i].first - points[i - 1].first);
        return points[i - 1].second + (points[i].second - points[i - 1].second) * T;
      }
    return points.back().second;
  }
};

// --- Player rules ---
/**
 * @brief The rules about the player that the AI knows and never learns (spec: "Player rules (not learned)").
 * Frame values are in frames at 60 per second.
 */
struct PlayerRules{
  Double staggerMax = 100;
  Double staggerDuration = 1.2;
  Double parryBuildup = 3;
  Double resetFraction = 0;
  Double decayRMax = 12;
  Double decayT = 3;
  Double decayQ = 2;
  Double hitStaggerRatio = 0.8;
  Double windowMin = 4;
  Double windowMax = 16;
  Double floorMin = 3;
  Double floorMax = 24;
  Double baseWindow = 10;
  Double meanDamage = 15;
  Double meanBlockBuildup = 10;
  Double meanParryRecoil = 5;
  Double playerRadius = 12;
  Double parryStance = 0.3;
  Double blockStagger = 1;
};

// --- Enemy AI parameters ---
/**
 * @brief All numbers that tune the adaptive AI of one enemy type, with the defaults of the specification's parameter reference.
 * They are read from the `[ai]` section of the enemy data file by `LoadEnemyData` (`SetAiValue`, `SetAiCurve`).
 * Times are seconds, the stagger meter and values are in meter units, damage in HP.
 */
struct EnemyAi{
  // --- Reference values ---
  Double referenceDamage = 15;
  Double referenceReach = 100;
  Double lungeScale = 1;
  // --- Personality (x = HP percent, y = 0..1) ---
  Curve aCurve;
  Curve cCurve;
  // --- Defence ---
  Double parryP0 = 0.5;
  Double parryF = 0.7;
  Double parryE = 2;
  Double blockB0 = 0.3;
  Double blockFb = 0.5;
  Double blockE = 2;
  Double seepageMin = 0.1;
  Double seepageMax = 0.6;
  Double seepageE = 2;
  Double winddownParryMul = 0.25;
  Double winddownBlockMul = 0.6;
  // --- Stagger ---
  Double staggerMax = 100;
  Double staggerDuration = 1.8;
  Double resetFraction = 0;
  Curve decayRate;
  // --- Value engine ---
  Double lambda = 0.8;
  Double beta = 0.2;
  Double staggerValue = 0;
  Double phiExp = 2;
  Double psi = 0.8;
  Double kappaCounter = 0.5;
  Double plausible = 0.03;
  Double referenceHorizon = 0.5;
  Double idleWait = 0.5;
  Double gRateFloor = 0.1;
  Double gap = 0.5;
  Double burstMargin = 0.1;
  // --- Learning ---
  Double priorStrength = 5;
  Double forgetting = 0.9;
  Double priorCap = 8;
  // --- Basket ---
  int basketSize = 5;
  int basketMaxCopies = 2;
  Double basketGamma = 0.5;
  Double rerollAfter = 2.5;
  Double rerollCooldown = 1.5;
  Double explore = 0.05;
  Double coverageMin = 0.15;
  // --- Selection ---
  Double reactionDelay = 0.16;
  Double softmaxTau = 0.1;
  Double softmaxC = 1;
  Double probMin = 0.05;
  Double probMax = 0.65;
  Double repetitionKappa = 0.5;
  Double repetitionEta = 0.6;
  int repetitionHistory = 4;
  Double sigmaDraw = 0.25;
  Double sigmaAct = 0.15;
  Double epsilonOff = 0.05;
  Double offBand = 1.5;
  // --- Network ---
  Double omega = 0.3;
  Double omegaIntent = 0.3;
  Double vetoMargin = 0.5;
  Double dwell = 0.2;
  Double intentMin = 0.03;
  Double slowTick = 0.1;
  string network;
  // --- Movement ---
  Double moveSpeed = 170;
  Double gravity = 2000;
  Double climbSpeed = 900;

  /**
   * @brief Fills the curves the data file did not give with the specification's example curves and derives `staggerValue`.
   * Call it after loading.
   */
  void finish(){
    if(aCurve.points.empty())
      aCurve.points = {{0, 0.9}, {40, 0.6}, {100, 0.4}};
    if(cCurve.points.empty())
      cCurve.points = {{0, 1.0}, {40, 0.6}, {100, 0.2}};
    if(decayRate.points.empty())
      decayRate.points = {{0, 0.0}, {1, 2.0}, {3, 12.0}};
    if(staggerValue <= 0)
      staggerValue = referenceDamage * 2;
  }

  /**
   * @brief Checks the numbers the way the specification asks ("Validation on load") and logs every problem.
   *
   * @return `true` if everything is usable.
   */
  bool validate() const{
    bool Ok = true;
    auto Fail = [&](const string& Text){
      LogError("AiParams.h", "EnemyAi::validate()", Text);
      Ok = false;
    };
    if(!aCurve.valid() || !cCurve.valid() || !decayRate.valid())
      Fail("A curve needs increasing x values.");
    if(referenceDamage <= 0 || referenceReach <= 0)
      Fail("referenceDamage and referenceReach must be positive.");
    if(staggerMax <= 0 || staggerDuration < 0)
      Fail("The stagger meter needs a positive maximum.");
    if(probMin < 0 || probMax > 1 || probMin >= probMax)
      Fail("The probability caps need 0 <= min < max <= 1.");
    if(forgetting <= 0 || forgetting > 1 || priorStrength < 0)
      Fail("forgetting must be in (0, 1] and priorStrength not negative.");
    if(basketSize < 1 || basketMaxCopies < 1)
      Fail("The basket needs a positive size and copy limit.");
    return Ok;
  }
};

// --- Key tables ---
inline Double* AiNumberSlot(EnemyAi& Ai, const string& Key){
  struct Entry{ const char* name; Double EnemyAi::* slot; };
  static const Entry Table[] = {
    {"referenceDamage", &EnemyAi::referenceDamage}, {"referenceReach", &EnemyAi::referenceReach}, {"lungeScale", &EnemyAi::lungeScale},
    {"parryP0", &EnemyAi::parryP0}, {"parryF", &EnemyAi::parryF}, {"parryE", &EnemyAi::parryE},
    {"blockB0", &EnemyAi::blockB0}, {"blockFb", &EnemyAi::blockFb}, {"blockE", &EnemyAi::blockE},
    {"seepageMin", &EnemyAi::seepageMin}, {"seepageMax", &EnemyAi::seepageMax}, {"seepageE", &EnemyAi::seepageE},
    {"winddownParryMul", &EnemyAi::winddownParryMul}, {"winddownBlockMul", &EnemyAi::winddownBlockMul},
    {"staggerMax", &EnemyAi::staggerMax}, {"staggerDuration", &EnemyAi::staggerDuration}, {"resetFraction", &EnemyAi::resetFraction},
    {"lambda", &EnemyAi::lambda}, {"beta", &EnemyAi::beta}, {"staggerValue", &EnemyAi::staggerValue}, {"phiExp", &EnemyAi::phiExp},
    {"psi", &EnemyAi::psi}, {"kappaCounter", &EnemyAi::kappaCounter}, {"plausible", &EnemyAi::plausible},
    {"referenceHorizon", &EnemyAi::referenceHorizon}, {"idleWait", &EnemyAi::idleWait}, {"gap", &EnemyAi::gap}, {"burstMargin", &EnemyAi::burstMargin},
    {"priorStrength", &EnemyAi::priorStrength}, {"forgetting", &EnemyAi::forgetting}, {"priorCap", &EnemyAi::priorCap},
    {"basketGamma", &EnemyAi::basketGamma}, {"rerollAfter", &EnemyAi::rerollAfter}, {"rerollCooldown", &EnemyAi::rerollCooldown},
    {"explore", &EnemyAi::explore}, {"coverageMin", &EnemyAi::coverageMin}, {"reactionDelay", &EnemyAi::reactionDelay},
    {"softmaxTau", &EnemyAi::softmaxTau}, {"softmaxC", &EnemyAi::softmaxC}, {"probMin", &EnemyAi::probMin}, {"probMax", &EnemyAi::probMax},
    {"repetitionKappa", &EnemyAi::repetitionKappa}, {"repetitionEta", &EnemyAi::repetitionEta},
    {"sigmaDraw", &EnemyAi::sigmaDraw}, {"sigmaAct", &EnemyAi::sigmaAct}, {"epsilonOff", &EnemyAi::epsilonOff}, {"offBand", &EnemyAi::offBand},
    {"omega", &EnemyAi::omega}, {"omegaIntent", &EnemyAi::omegaIntent}, {"vetoMargin", &EnemyAi::vetoMargin},
    {"dwell", &EnemyAi::dwell}, {"intentMin", &EnemyAi::intentMin}, {"slowTick", &EnemyAi::slowTick}, {"moveSpeed", &EnemyAi::moveSpeed}, {"gRateFloor", &EnemyAi::gRateFloor}, {"gravity", &EnemyAi::gravity}, {"climbSpeed", &EnemyAi::climbSpeed}
  };
  for(const Entry& E : Table)
    if(Key == E.name)
      return &(Ai.*(E.slot));
  return nullptr;
}

/**
 * @brief Sets one number of the AI parameters by its key. Integer parameters (`basketSize`, `basketMaxCopies`, `repetitionHistory`) are rounded.
 *
 * @param Ai Parameters to change.
 * @param Key Name of the parameter, the same as the member name.
 * @param Value New value.
 * @return `false` if the key is unknown.
 */
inline bool SetAiValue(EnemyAi& Ai, const string& Key, Double Value){
  if(Key == "basketSize"){
    Ai.basketSize = static_cast<int>(Value.raw() + 0.5);
    return true;
  }
  if(Key == "basketMaxCopies"){
    Ai.basketMaxCopies = static_cast<int>(Value.raw() + 0.5);
    return true;
  }
  if(Key == "repetitionHistory"){
    Ai.repetitionHistory = static_cast<int>(Value.raw() + 0.5);
    return true;
  }
  Double* Slot = AiNumberSlot(Ai, Key);
  if(Slot == nullptr)
    return false;
  *Slot = Value;
  return true;
}

/**
 * @brief Sets one curve of the AI parameters by its key (`aCurve`, `cCurve`, `decayRate`).
 *
 * @param Ai Parameters to change.
 * @param Key Name of the curve.
 * @param Text Curve points, see `Curve::parse`.
 * @return `false` if the key is unknown or the text is not a curve.
 */
inline bool SetAiCurve(EnemyAi& Ai, const string& Key, const string& Text){
  if(Key == "aCurve")
    return Ai.aCurve.parse(Text);
  if(Key == "cCurve")
    return Ai.cCurve.parse(Text);
  if(Key == "decayRate")
    return Ai.decayRate.parse(Text);
  return false;
}
