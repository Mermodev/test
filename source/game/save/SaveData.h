#pragma once

// ============================================================
// SaveData
// ------------------------------------------------------------
// LIBRARY PURPOSE: Persistent data written to a save file.
// ============================================================


#include <string>
#include "../ai/BehaviourMemory.h"

struct SaveData
{
    std::string LevelId;
    BehaviourMemory SharedEnemyMemory;
    float PlayerHP = 0.0f;
    Vector2 PlayerPosition;
};
