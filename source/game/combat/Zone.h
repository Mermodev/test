#pragma once

// ============================================================
// Zone
// ------------------------------------------------------------
// LIBRARY PURPOSE: The radial enemy zone map and coverage calculations.
// ============================================================


#include <cstddef>
#include <vector>
#include "../../lib/Sector.h"

struct Zone
{
    std::size_t Ring = 0;
    std::size_t Segment = 0;
    Sector Sector;

    float Area = 0.0f;
    float PlayerCoverage = 0.0f;
    float AttackCoverage = 0.0f;
};

struct ZoneMapConfig
{
    std::size_t Rings = 4;
    std::size_t Segments = 16;
    float RingSize = 32.0f;
};

class ZoneMap
{
public:
    // Builds the zone map from its configuration.
    // TODO: Implement this function.
    bool build(const Vector2& Origin, const ZoneMapConfig& Config) {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
    // Returns the finite zones used for calculations.
    // TODO: Implement this function.
    std::vector<Zone>& finiteZones() {}

    // ALGORITHM: AABB rejection + polygon clipping/area.
    // TIME: O(Z * (N*M)) worst case, with O(Z) zone storage.
    // Calculates how much of each zone the player covers.
    // TODO: Implement this function.
    void calculatePlayerCoverage(const HitboxSet& PlayerHitboxes, const Transform& PlayerTransform) {}

    // ALGORITHM: same broad-phase + clipping pipeline as player coverage.
    // TIME: O(Z * (N*M)) worst case.
    // Calculates how much of each zone an attack covers.
    // TODO: Implement this function.
    void calculateAttackCoverage(const HitboxSet& AttackHitboxes, const Transform& AttackTransform) {}

    // Adds neighboring prediction without subtracting the source zone.
    // TIME: O(Z), MEMORY: O(1) auxiliary.
    // Adds neighbouring-zone weight for movement prediction.
    // TODO: Implement this function.
    void spreadPrediction(float Weight) {}
};
