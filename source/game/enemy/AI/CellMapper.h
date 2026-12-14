#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "AiParams.h"

// --- Grid ---
/**
 * @brief The shared cell space around the enemy: rings (distances in multiples of the reference reach) and sectors (angles relative to the facing).
 * Default is 3 rings x 6 sectors = 18 cells, sectors are narrower in front than behind.
 */
struct CellGrid{
  vector<Double> ringBounds = {0, 0.6, 1.3, 2.2};
  vector<Double> sectorCenters = {0, 0.9, 2.0, 3.141592653589793, 4.28, 5.38};

  int rings() const{
    return int(ringBounds.size()) - 1;
  }

  int sectors() const{
    return int(sectorCenters.size());
  }

  int cells() const{
    return rings() * sectors();
  }

  Double ringCenter(int I) const{
    return (ringBounds[I] + ringBounds[I + 1]) / 2;
  }

  Double maxRange() const{
    return ringBounds.back();
  }

  Double sectorStart(int J) const{
    int Prev = (J + sectors() - 1) % sectors();
    Double Start = (sectorCenters[Prev] + sectorCenters[J]) / 2;
    if(J == 0)
      Start = (sectorCenters[Prev] - 2 * Double(3.141592653589793) + sectorCenters[J]) / 2;
    return Start;
  }

  Double sectorEnd(int J) const{
    int Next = (J + 1) % sectors();
    Double End = (sectorCenters[J] + sectorCenters[Next]) / 2;
    if(J == sectors() - 1)
      End = (sectorCenters[J] + sectorCenters[Next] + 2 * Double(3.141592653589793)) / 2;
    return End;
  }

  /**
   * @brief Checks that the boundaries increase (spec: validation on load).
   *
   * @return `true` if the grid is usable.
   */
  bool valid() const{
    for(size_t i = 1; i < ringBounds.size(); i++)
      if(!(ringBounds[i] > ringBounds[i - 1]))
        return false;
    for(size_t j = 1; j < sectorCenters.size(); j++)
      if(!(sectorCenters[j] > sectorCenters[j - 1]))
        return false;
    return ringBounds.size() >= 2 && sectorCenters.size() >= 2;
  }
};

/**
 * @brief Soft membership of a position in the cells: pairs of cell index and weight, the weights sum to 1. Empty when out of range.
 */
struct CellWeights{
  vector<pair<int, Double>> w;

  bool inRange() const{
    return !w.empty();
  }
};

/**
 * @brief Angle in radians from 0 to 2 pi of an offset, measured against the enemy's facing (x forward, y down). Mirroring the facing keeps sector meaning.
 *
 * @param Offset Offset from the enemy to a point, in world units.
 * @param Facing 1 or -1.
 * @return The angle relative to the facing.
 */
inline Double RelativeAngle(Vector2 Offset, int Facing){
  Double A = Atan2(Offset.y, Offset.x * Facing);
  return A < 0 ? A + Double(6.283185307179586) : A;
}

/**
 * @brief Maps a position to soft cell weights: linear between ring centres and between sector centres (with wrap-around), bilinear product.
 *
 * @param Grid The grid.
 * @param Offset Offset from the enemy to the point, in world units.
 * @param Facing 1 or -1.
 * @param Reach Reference reach in world units.
 * @return The weights, empty when the point is beyond the last ring.
 */
inline CellWeights MapCells(const CellGrid& Grid, Vector2 Offset, int Facing, Double Reach){
  CellWeights Out;
  Double D = Offset.length() / Reach;
  if(D > Grid.maxRange())
    return Out;
  int K = Grid.rings();
  int R = Grid.sectors();
  Double RingW[2] = {1, 0};
  int RingI[2] = {0, 0};
  if(D <= Grid.ringCenter(0))
    RingI[0] = 0;
  else if(D >= Grid.ringCenter(K - 1))
    RingI[0] = K - 1;
  else
    for(int i = 0; i + 1 < K; i++)
      if(D <= Grid.ringCenter(i + 1)){
        Double Span = Grid.ringCenter(i + 1) - Grid.ringCenter(i);
        RingI[0] = i;
        RingI[1] = i + 1;
        RingW[0] = (Grid.ringCenter(i + 1) - D) / Span;
        RingW[1] = Double(1) - RingW[0];
        break;
      }
  Double A = RelativeAngle(Offset, Facing);
  Double TwoPi = 6.283185307179586;
  int SecI[2] = {0, 0};
  Double SecW[2] = {1, 0};
  for(int j = 0; j < R; j++){
    int Next = (j + 1) % R;
    Double From = Grid.sectorCenters[j];
    Double To = j + 1 < R ? Grid.sectorCenters[Next] : Grid.sectorCenters[Next] + TwoPi;
    Double Probe = A;
    if(Probe < Grid.sectorCenters[0] && j == R - 1)
      Probe += TwoPi;
    if(Probe >= From && Probe <= To){
      SecI[0] = j;
      SecI[1] = Next;
      SecW[0] = (To - Probe) / (To - From);
      SecW[1] = Double(1) - SecW[0];
      break;
    }
  }
  for(int a = 0; a < 2; a++)
    for(int b = 0; b < 2; b++){
      Double Weight = RingW[a] * SecW[b];
      if(Weight > 1e-9)
        Out.w.push_back({RingI[a] * R + SecI[b], Weight});
    }
  Double Sum = 0;
  for(const auto& P : Out.w)
    Sum += P.second;
  for(auto& P : Out.w)
    P.second /= Sum;
  return Out;
}

/**
 * @brief Returns the center of a cell as an offset in the enemy's local space (x forward), in world units.
 *
 * @param Grid The grid.
 * @param Cell Cell index `ring * sectors + sector`.
 * @param Reach Reference reach in world units.
 * @return The cell center.
 */
inline Vector2 CellCenter(const CellGrid& Grid, int Cell, Double Reach){
  int Ring = Cell / Grid.sectors();
  int Sector = Cell % Grid.sectors();
  return Vector2(Cos(Grid.sectorCenters[Sector]), Sin(Grid.sectorCenters[Sector])) * (Grid.ringCenter(Ring) * Reach);
}

/**
 * @brief Returns quasi-random points spread evenly by area inside a cell, in the enemy's local space (x forward), in world units.
 * Points of a ring segment use `rho = sqrt(Rin^2 + u (Rout^2 - Rin^2))` and a Halton sequence for `u` and the angle.
 *
 * @param Grid The grid.
 * @param Cell Cell index.
 * @param Reach Reference reach in world units.
 * @param Count Number of points.
 * @return The points.
 */
inline vector<Vector2> CellSamples(const CellGrid& Grid, int Cell, Double Reach, int Count){
  int Ring = Cell / Grid.sectors();
  int Sector = Cell % Grid.sectors();
  Double In = Grid.ringBounds[Ring];
  Double Out = Grid.ringBounds[Ring + 1];
  Double From = Grid.sectorStart(Sector);
  Double To = Grid.sectorEnd(Sector);
  auto Halton = [](int Index, int Base){
    double F = 1, R = 0;
    while(Index > 0){
      F /= Base;
      R += F * (Index % Base);
      Index /= Base;
    }
    return R;
  };
  vector<Vector2> Points;
  for(int i = 1; i <= Count; i++){
    Double U = Halton(i, 2);
    Double V = Halton(i, 3);
    Double Rho = Sqrt(In * In + U * (Out * Out - In * In)) * Reach;
    Double Angle = From + (To - From) * V;
    Points.push_back(Vector2(Cos(Angle), Sin(Angle)) * Rho);
  }
  return Points;
}
