#pragma once

// ============================================================
// PlayerCombat
// ------------------------------------------------------------
// LIBRARY PURPOSE: Player-side attacks, parries, dodges, and combat updates.
// ============================================================


#include "Player.h"

class PlayerCombat
{
public:
    // Starts a player attack.
    // TODO: Implement this function.
    void beginAttack(Player& Player, const Attack& Attack) {}
    // Starts a player parry.
    // TODO: Implement this function.
    void beginParry(Player& Player) {}
    // Starts a player dodge.
    // TODO: Implement this function.
    void beginDodge(Player& Player) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(Player& Player, float DeltaTime) {}
};
