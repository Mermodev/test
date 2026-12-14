// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <string>
#include <vector>
#include "Window.h"

// --- Menu ---
/**
 * @brief One row of the pause menu: a name, the current value (empty for plain actions), whether it can be used and whether `Left` and `Right` change it.
 */
struct MenuItem{
  string label;
  string value;
  bool enabled = true;
  bool changes = false;
};

inline const int MenuRowHeight = 30;
inline const int MenuWidth = 480;

/**
 * @brief Returns the top edge of the menu rows so the menu is centered in the window.
 *
 * @param Win The window.
 * @param Count Number of rows.
 * @return The y of the first row.
 */
inline int MenuTop(const GameWindow& Win, int Count){
  return Win.height() / 2 - (Count * MenuRowHeight) / 2;
}

/**
 * @brief Returns which row a mouse position is over.
 *
 * @param Win The window.
 * @param Count Number of rows.
 * @param X Mouse x in window pixels.
 * @param Y Mouse y in window pixels.
 * @return The row index, or -1 if the mouse is not over a row.
 */
inline int MenuHit(const GameWindow& Win, int Count, int X, int Y){
  int Left = Win.width() / 2 - MenuWidth / 2;
  int Row = (Y - MenuTop(Win, Count)) / MenuRowHeight;
  if(Y < MenuTop(Win, Count) || X < Left || X > Left + MenuWidth || Row < 0 || Row >= Count)
    return -1;
  return Row;
}

/**
 * @brief Draws the pause menu over the frozen game.
 *
 * @param Win The window to draw into.
 * @param Items The rows.
 * @param Selected The highlighted row.
 */
inline void DrawMenu(GameWindow& Win, const vector<MenuItem>& Items, int Selected){
  int Count = static_cast<int>(Items.size());
  int Left = Win.width() / 2 - MenuWidth / 2;
  int Top = MenuTop(Win, Count);
  Win.fillRect(Left - 24, Top - 56, MenuWidth + 48, Count * MenuRowHeight + 84, Rgb(14, 16, 24));
  Win.drawRect(Left - 24, Top - 56, MenuWidth + 48, Count * MenuRowHeight + 84, Rgb(110, 118, 150));
  Win.drawText(Left, Top - 28, "PAUSED   (up/down: choose, left/right or enter: change, esc: resume)", Rgb(230, 235, 255));
  for(int i = 0; i < Count; i++){
    int Y = Top + i * MenuRowHeight;
    Color Ink = Items[i].enabled ? Rgb(225, 228, 240) : Rgb(110, 112, 125);
    if(i == Selected)
      Win.fillRect(Left - 8, Y, MenuWidth + 16, MenuRowHeight - 4, Rgb(52, 60, 96));
    Win.drawText(Left, Y + 19, Items[i].label, Ink);
    if(!Items[i].value.empty())
      Win.drawText(Left + 230, Y + 19, Items[i].changes ? "<  " + Items[i].value + "  >" : Items[i].value, Items[i].enabled ? Rgb(255, 230, 150) : Ink);
  }
}
