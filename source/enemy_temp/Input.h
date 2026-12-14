// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once

// --- Actions ---
/**
 * @brief Things the player can ask for, independent from the keys that trigger them.
 */
enum class Action{
  Left,
  Right,
  Jump,
  Attack,
  Heavy,
  Dodge,
  Parry,
  Block,
  Down,
  Restart,
  Quit,
  Debug,
  Interact,
  Count
};

inline constexpr int ActionCount = static_cast<int>(Action::Count);

// --- Input state ---
/**
 * @brief The input of one step. `held` is true while an action is down, `pressed` only on the step it went down.
 * It is plain data, so the game, a bot or a test can all fill it.
 */
struct InputState{
  bool held[ActionCount] = {};
  bool pressed[ActionCount] = {};

  /**
   * @brief Tells whether an action is down.
   *
   * @param Which Action to look at.
   * @return `true` while the action is held.
   */
  bool isHeld(Action Which) const{
    return held[static_cast<int>(Which)];
  }

  /**
   * @brief Tells whether an action went down on this step.
   *
   * @param Which Action to look at.
   * @return `true` only on the step the action went down.
   */
  bool isPressed(Action Which) const{
    return pressed[static_cast<int>(Which)];
  }

  /**
   * @brief Sets an action as held, and as pressed when `NewPress` is true.
   *
   * @param Which Action to set.
   * @param NewPress `true` if the action went down on this step.
   */
  void set(Action Which, bool NewPress = false){
    held[static_cast<int>(Which)] = true;
    pressed[static_cast<int>(Which)] = NewPress;
  }

  /**
   * @brief Forgets the edges (`pressed`), used between the fixed steps of one frame so a press is only seen once.
   */
  void clearPressed(){
    for(int i = 0; i < ActionCount; i++)
      pressed[i] = false;
  }
};
