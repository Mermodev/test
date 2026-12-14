#pragma once
#include <vector>
#include "Simulator.h"

// --- Career ---
/**
 * @brief The result of a campaign of fights against one style: the per-fight results in order, so adaptation over time can be inspected.
 */
struct CareerResult{
  string style;
  vector<FightResult> fights;
};

/**
 * @brief Runs `Count` fights in a row of an enemy with a brain against one scripted style. The learned model in the enemy's brain carries over from fight
 * to fight (this is the "career" of the spec: learning is committed between fights).
 *
 * @param Foe Enemy with a brain.
 * @param Style The scripted opponent.
 * @param Count Number of fights.
 * @param Seed Seed for the opponent's random generator.
 * @return The results.
 */
inline CareerResult RunCareer(Enemy& Foe, const PlayStyle& Style, int Count, uint64_t Seed = 7){
  CareerResult Out;
  Out.style = Style.name;
  Random Rng(Seed);
  for(int i = 0; i < Count; i++){
    Out.fights.push_back(SimulateFight(Foe, Style, Rng));
    LogInfo("Career.h", "RunCareer", "Fight finished.", {MakeVar("style", Style.name), MakeVar("fight", i + 1), MakeVar("enemyWon", Out.fights.back().enemyWon), MakeVar("enemyHits", Out.fights.back().enemyHits)});
  }
  return Out;
}
