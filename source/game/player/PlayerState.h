#pragma once

// ============================================================
// PlayerState
// ------------------------------------------------------------
// LIBRARY PURPOSE: The player's current movement and combat state.
// ============================================================


enum class PlayerState
{
    Normal,
    Attacking,
    WindingUp,
    Parrying,
    Deflecting,
    Recovering,
    Staggered,
    Dodging,
    Dead
};
