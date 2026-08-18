#pragma once

// ============================================================
// EnvironmentObject
// ------------------------------------------------------------
// LIBRARY PURPOSE: A placed instance of an environment object.
// ============================================================


#include <string>
#include "EnvironmentType.h"
#include "../../lib/Transform.h"

struct EnvironmentObject
{
    std::string Id;
    const EnvironmentType* Type = nullptr;
    Transform Transform;

    // Checks whether this object interacts with a layer.
    // TODO: Implement this function.
    bool interactsWith(Layer Other) const {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
};
