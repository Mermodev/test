#pragma once

// ============================================================
// Observation
// ------------------------------------------------------------
// LIBRARY PURPOSE: A small record of a combat observation.
// ============================================================


#include <string>

enum class ObservationType
{
    PlayerHit,
    PlayerParried,
    EnemyHit,
    EnemyParried
};

struct Observation
{
    ObservationType Type;
    std::string AttackId;
    float Time = 0.0f;
};
