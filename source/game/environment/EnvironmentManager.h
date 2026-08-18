#pragma once

// ============================================================
// EnvironmentManager
// ------------------------------------------------------------
// LIBRARY PURPOSE: Creates, updates, and owns environment objects.
// ============================================================


#include <vector>
#include "EnvironmentObject.h"

class EnvironmentManager
{
public:
    // Creates and stores a runtime object.
    // TODO: Implement this function.
    EnvironmentObject& spawn(const EnvironmentObject& Definition, const Transform& Transform) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
    // Returns all currently stored objects.
    // TODO: Implement this function.
    std::vector<EnvironmentObject>& all() {}
};
