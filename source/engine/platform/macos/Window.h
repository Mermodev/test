#pragma once

// ============================================================
// macOS Window Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Placeholder for the future native macOS window.
// ============================================================

inline bool GameWindow::create(const WindowConfig&) { return false; }
inline void GameWindow::destroy() {}
inline void GameWindow::pollEvents() {}
inline void GameWindow::present(const std::uint32_t*, int, int) {}
inline bool GameWindow::shouldClose() const { return true; }
inline int GameWindow::width() const { return 0; }
inline int GameWindow::height() const { return 0; }
