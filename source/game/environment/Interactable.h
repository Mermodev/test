#pragma once

// ============================================================
// Interactable
// ------------------------------------------------------------
// LIBRARY PURPOSE: The common interface for interactable objects.
// ============================================================


#include "EnvironmentObject.h"

class Interactable
{
public:
    virtual ~Interactable() = default;
    // Checks whether this object can be used.
    // TODO: Implement this function.
    virtual bool canInteract() const {}
    // Performs the object interaction.
    // TODO: Implement this function.
    virtual void interact() {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    virtual void update(float DeltaTime) {}
};
