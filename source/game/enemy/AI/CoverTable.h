#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "../EnemyData.h"
#include "CellMapper.h"

// --- Coverage ---
/**
 * @brief Precomputed `cov(a, c)`: the fraction of cell `c` covered by attack `a`'s hitbox, grown by the player's body radius and moved by the attack's lunge.
 * The attack hitbox is the polygon hitbox of the attack data, in the enemy's local space (origin at the enemy position, facing right), so no extra geometry is needed.
 * Built once at load with 256 quasi-random points per cell.
 */
struct CoverTable{
  CellGrid grid;
  Double reach = 100;
  vector<vector<Double>> table;

  /**
   * @brief Builds the table.
   *
   * @param _grid The cell grid.
   * @param Attacks Attacks of the enemy.
   * @param _reach Reference reach in world units.
   * @param PlayerRadius Radius that grows the hitbox.
   * @param Samples Points per cell.
   */
  void build(const CellGrid& _grid, const vector<EnemyAttackData>& Attacks, Double _reach, Double PlayerRadius, int Samples = 256){
    grid = _grid;
    reach = _reach;
    table.assign(Attacks.size(), vector<Double>(grid.cells(), Double(0)));
    for(size_t a = 0; a < Attacks.size(); a++){
      Hitbox Area = Attacks[a].hitbox.translated(Vector2(Attacks[a].lunge, 0));
      for(int c = 0; c < grid.cells(); c++){
        vector<Vector2> Points = CellSamples(grid, c, reach, Samples);
        int Inside = 0;
        for(const Vector2& P : Points)
          if(Area.distance(Point(P.x, P.y)) <= PlayerRadius)
            Inside++;
        table[a][c] = Double(Inside) / Double(Samples);
      }
    }
    LogInfo("CoverTable.h", "CoverTable::build", "Coverage table built.", {MakeVar("attacks", Attacks.size()), MakeVar("cells", grid.cells()), MakeVar("samples", Samples)});
  }

  /**
   * @brief Returns `cov(a, c)`.
   *
   * @param Attack Attack index.
   * @param Cell Cell index.
   * @return Coverage from 0 to 1.
   */
  Double at(int Attack, int Cell) const{
    if(Attack < 0 || Attack >= int(table.size()) || Cell < 0 || Cell >= grid.cells())
      return 0;
    return table[Attack][Cell];
  }

  /**
   * @brief Runtime coverage: the table read with soft cell weights, `sum_c w_c cov(a, c)`.
   *
   * @param Attack Attack index.
   * @param Weights Soft cell weights of the predicted player position.
   * @return Coverage from 0 to 1, 0 when out of range.
   */
  Double runtime(int Attack, const CellWeights& Weights) const{
    Double Sum = 0;
    for(const auto& P : Weights.w)
      Sum += P.second * at(Attack, P.first);
    return Sum;
  }
};
