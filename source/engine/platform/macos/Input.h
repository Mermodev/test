#pragma once

// ============================================================
// macOS Input Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Placeholder for the future native macOS keyboard layer.
// ============================================================

inline void Input::beginFrame() {}
inline void Input::processEvents() {}
inline bool Input::isDown(Key) const { return false; }
inline bool Input::pressed(Key) const { return false; }
inline bool Input::released(Key) const { return false; }
