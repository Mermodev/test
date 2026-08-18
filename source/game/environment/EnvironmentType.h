#pragma once

// ============================================================
// EnvironmentType
// ------------------------------------------------------------
// LIBRARY PURPOSE: Shared data describing an environment object type.
// ============================================================


#include <string>
#include <vector>
#include "Layer.h"
#include "../../lib/Hitbox.h"

struct EnvironmentType
{
    std::string Id;
    Layer RenderLayer = Layer::Decoration;
    std::vector<Layer> InteractsWith;
    HitboxSet Hitboxes;
    std::string TexturePath;
    std::vector<std::string> SoundPaths;
    bool Interactable = false;

    // Checks whether this object interacts with a layer.
    // TODO: Implement this function.
    bool interactsWith(Layer Other) const {}
};
