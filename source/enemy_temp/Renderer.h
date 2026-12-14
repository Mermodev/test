// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <cmath>
#include <string>
#include <sstream>
#include "../lib/Math/Math.h"
#include "../game/enemy/Enemy.h"
#include "../game/Sprite.h"
#include "World.h"
#include "Window.h"

// --- Helpers ---
inline int Px(Double Value){
  return static_cast<int>(floor(Value.raw() + 0.5));
}

inline Color Mix(Color A, Color B, Double AmountIn){
  double Amount = AmountIn.raw();
  Amount = Amount < 0 ? 0 : (Amount > 1 ? 1 : Amount);
  return Rgb(static_cast<int>(A.r + (B.r - A.r) * Amount), static_cast<int>(A.g + (B.g - A.g) * Amount), static_cast<int>(A.b + (B.b - A.b) * Amount));
}

inline vector<pair<int, int>> Corners(const Polygon& Piece){
  vector<pair<int, int>> Out;
  for(const Point& P : Piece.vertices)
    Out.push_back({Px(P.x), Px(P.y)});
  return Out;
}

inline void FillBox(GameWindow& Win, const Hitbox& Shape, Color Fill){
  for(const Polygon& Piece : Shape.pieces)
    Win.fillPolygon(Corners(Piece), Fill);
}

inline void OutlineBox(GameWindow& Win, const Hitbox& Shape, Color Line){
  for(const Polygon& Piece : Shape.pieces)
    Win.drawPolygon(Corners(Piece), Line);
}

inline void DrawBar(GameWindow& Win, int X, int Y, int Width, int Height, Double FractionIn, Color Fill, const string& Label){
  double Fraction = FractionIn.raw();
  Fraction = Fraction < 0 ? 0 : (Fraction > 1 ? 1 : Fraction);
  Win.fillRect(X - 2, Y - 2, Width + 4, Height + 4, Rgb(10, 10, 14));
  Win.fillRect(X, Y, Width, Height, Rgb(50, 50, 60));
  Win.fillRect(X, Y, static_cast<int>(Width * Fraction), Height, Fill);
  Win.drawText(X + 4, Y + Height - 3, Label, Rgb(255, 255, 255));
}

inline string EnemyStateName(EnemyState State){
  switch(State){
    case EnemyState::Idle:
      return "Idle";
    case EnemyState::Windup:
      return "Windup";
    case EnemyState::Active:
      return "Active";
    case EnemyState::Recovery:
      return "Recovery";
    case EnemyState::Stunned:
      return "Stunned";
    case EnemyState::Moving:
      return "Moving";
    default:
      return "Dead";
  }
}

inline string PlayerStateName(PlayerState State){
  switch(State){
    case PlayerState::Free:
      return "Free";
    case PlayerState::Attack:
      return "Attack";
    case PlayerState::Dodge:
      return "Dodge";
    case PlayerState::Hurt:
      return "Hurt";
    case PlayerState::Parry:
      return "Parry";
    case PlayerState::Block:
      return "Block";
    case PlayerState::Stagger:
      return "STAGGERED";
    default:
      return "Dead";
  }
}

/**
 * @brief Returns the name of the animation that fits what the enemy is doing (`idle`, `walk`, `jump`, `windup`, `attack`, `recovery`, `hurt`, `stunned`, `dead`).
 *
 * @param Foe The enemy.
 * @return The animation name.
 */
inline string EnemyAnimation(const Enemy& Foe){
  if(Foe.state == EnemyState::Dead)
    return "dead";
  if(Foe.hurtTimer > 0)
    return "hurt";
  if(Foe.state == EnemyState::Stunned)
    return "stunned";
  if(Foe.state == EnemyState::Windup)
    return "windup";
  if(Foe.state == EnemyState::Active)
    return "attack";
  if(Foe.state == EnemyState::Recovery)
    return "recovery";
  if(Foe.airborne)
    return "jump";
  if(Foe.state == EnemyState::Moving)
    return "walk";
  return "idle";
}

/**
 * @brief Draws one frame of a sprite sheet with the anchor on the given feet position, mirrored when the character faces left. Runs of equal pixels are drawn as one rectangle.
 *
 * @param Win Window to draw into (the world view must be set).
 * @param Sheet The sprite sheet.
 * @param Frame Index of the frame in the sheet.
 * @param Feet World position of the middle of the feet.
 * @param Facing 1 for right, -1 for left.
 * @param Tint Color to mix into every pixel.
 * @param TintAmount How strongly the tint is mixed in, 0 to 1.
 */
inline void DrawSprite(GameWindow& Win, const SpriteSheet& Sheet, int Frame, Vector2 Feet, int Facing, Color Tint, Double TintAmount){
  if(Frame < 0 || Frame >= static_cast<int>(Sheet.frames.size()))
    return;
  const SpriteFrame& F = Sheet.frames[Frame];
  for(int y = 0; y < F.height; y++){
    int Top = Px(Feet.y + (Double(y) - Sheet.anchorY) * Sheet.scale);
    int Bottom = Px(Feet.y + (Double(y + 1) - Sheet.anchorY) * Sheet.scale);
    int x = 0;
    while(x < F.width){
      int Index = F.at(x, y);
      if(Index < 0){
        x++;
        continue;
      }
      int End = x;
      while(End < F.width && F.at(End, y) == Index)
        End++;
      Double A = (Double(x) - Sheet.anchorX) * Sheet.scale;
      Double B = (Double(End) - Sheet.anchorX) * Sheet.scale;
      int Left = Px(Facing > 0 ? Feet.x + A : Feet.x - B);
      int Right = Px(Facing > 0 ? Feet.x + B : Feet.x - A);
      const SpriteColor& C = Sheet.palette[Index];
      Win.fillRect(Left, Top, Right - Left, Bottom - Top, Mix(Rgb(C.r, C.g, C.b), Tint, TintAmount));
      x = End;
    }
  }
}

// --- Camera ---
/**
 * @brief The top left corner of what the camera shows, in world units, and whether it was placed yet.
 */
struct Camera{
  Double x = 0;
  Double y = 0;
  bool placed = false;
};

/**
 * @brief Returns how many pixels one world unit takes: the window height always shows 544 world units, so a bigger window shows the same area bigger.
 *
 * @param Win The window.
 * @return The zoom factor.
 */
inline Double ViewScale(const GameWindow& Win){
  return Double(Win.height()) / 544;
}

/**
 * @brief Moves the camera smoothly so the player is in view (a little towards the enemy) and the view stays inside the level.
 *
 * @param Cam Camera to move.
 * @param Win Window that gives the size of the view.
 * @param Scene The world.
 * @param Dt Seconds since the last call.
 */
inline void UpdateCamera(Camera& Cam, const GameWindow& Win, const World& Scene, Double Dt){
  Double Scale = ViewScale(Win);
  Double ViewW = Double(Win.width()) / Scale;
  Double ViewH = Double(Win.height()) / Scale;
  Double FocusX = Scene.player.body.position.x + Clamp((Scene.enemy.position.x - Scene.player.body.position.x) * 0.25, Double(-160), Double(160));
  Double TargetX = FocusX - ViewW / 2;
  Double TargetY = Scene.player.body.position.y - ViewH * 0.6;
  TargetX = Scene.level.width() <= ViewW ? (Scene.level.width() - ViewW) / 2 : Clamp(TargetX, Double(0), Scene.level.width() - ViewW);
  TargetY = Scene.level.height() <= ViewH ? (Scene.level.height() - ViewH) / 2 : Clamp(TargetY, Double(0), Scene.level.height() - ViewH);
  if(!Cam.placed){
    Cam.x = TargetX;
    Cam.y = TargetY;
    Cam.placed = true;
    return;
  }
  Double Blend = Double(1) - Exp(Double(-10) * Dt);
  Cam.x += (TargetX - Cam.x) * Blend;
  Cam.y += (TargetY - Cam.y) * Blend;
}

// --- Drawing ---
/**
 * @brief Draws the whole world into the window's back buffer. Call `GameWindow::present` afterwards to show it.
 *
 * @param Win Window to draw into.
 * @param Scene World to draw.
 * @param Debug `true` to also show hitboxes and state names.
 * @param Cam The camera (what part of the level is shown).
 * @param Toast A short message shown at the bottom, empty for none.
 */
inline void DrawWorld(GameWindow& Win, const World& Scene, bool Debug, const Camera& Cam, const string& Toast, const SpriteSheet* Sheet = nullptr){
  Win.clear(Rgb(Scene.level.backR, Scene.level.backG, Scene.level.backB));
  Win.setView(Cam.x.raw(), Cam.y.raw(), ViewScale(Win).raw());
  for(int X = 0; X <= Px(Scene.level.width()); X += 128)
    Win.drawLine(X, 0, X, Px(Scene.level.height()), Rgb(31, 34, 46));
  for(int Y = 0; Y <= Px(Scene.level.height()); Y += 128)
    Win.drawLine(0, Y, Px(Scene.level.width()), Y, Rgb(31, 34, 46));
  for(int Pass = 0; Pass < 3; Pass++)
    for(const Prop& P : Scene.level.props){
      ObjectKind Kind = P.def.kind;
      int Layer = Kind == ObjectKind::Decor ? 0 : (Kind == ObjectKind::Portal ? 1 : 2);
      if(Layer != Pass || Kind == ObjectKind::PlayerStart || Kind == ObjectKind::EnemyStart)
        continue;
      Color Fill = Rgb(P.def.colorR, P.def.colorG, P.def.colorB);
      int X = Px(P.box.min.x), Y = Px(P.box.min.y), W = Px(P.box.width()), H = Px(P.box.height());
      Win.fillRect(X, Y, W, H, Fill);
      if(Kind == ObjectKind::Portal){
        Win.fillRect(X + 6, Y + 6, W - 12, H - 6, Mix(Fill, Rgb(255, 255, 255), 0.35));
        Win.drawText(X, Y - 6, P.target, Rgb(230, 230, 250));
      }
      else if(P.def.hasEdge && P.exposed)
        Win.fillRect(X, Y, W, 3, Rgb(P.def.edgeR, P.def.edgeG, P.def.edgeB));
    }
  const Enemy& Foe = Scene.enemy;
  Color Base = Rgb(Foe.data.colorR, Foe.data.colorG, Foe.data.colorB);
  Color FoeColor = Base;
  if(Foe.state == EnemyState::Windup)
    FoeColor = Mix(Base, Rgb(255, 220, 80), Foe.progress());
  else if(Foe.state == EnemyState::Active)
    FoeColor = Rgb(255, 90, 60);
  else if(Foe.state == EnemyState::Stunned)
    FoeColor = Rgb(110, 130, 200);
  else if(Foe.state == EnemyState::Dead)
    FoeColor = Rgb(70, 60, 60);
  if(Foe.hurtTimer > 0)
    FoeColor = Rgb(255, 255, 255);
  Hitbox FoeBody = Foe.body();
  Hitbox Area;
  if(Foe.attackArea(Area)){
    if(Foe.state == EnemyState::Windup){
      OutlineBox(Win, Area, Rgb(255, 220, 80));
      AABB Box = Area.bounds();
      Win.fillRect(Px(Box.min.x), Px(Box.max.y) - 4, Px(Box.width() * Foe.progress()), 4, Rgb(255, 220, 80));
    }
    else
      FillBox(Win, Area, Rgb(235, 70, 50));
  }
  AABB FoeBox = FoeBody.bounds();
  if(Sheet != nullptr && !Sheet->empty()){
    Color Tint = Rgb(255, 255, 255);
    Double Amount = 0;
    if(Foe.hurtTimer > 0)
      Amount = 0.8;
    else if(Foe.state == EnemyState::Stunned){
      Tint = Rgb(110, 130, 255);
      Amount = 0.35;
    }
    else if(Foe.state == EnemyState::Windup){
      Tint = Rgb(255, 220, 80);
      Amount = Foe.progress() * 0.45;
    }
    string Name = EnemyAnimation(Foe);
    int Frame = (Name == "windup" || Name == "attack" || Name == "recovery") ? Sheet->frameAtProgress(Name, Foe.progress()) : Sheet->frameAt(Name, Scene.time);
    DrawSprite(Win, *Sheet, Frame, Vector2(Foe.position.x, Foe.position.y + Foe.data.height / 2), Foe.facing, Tint, Amount);
  }
  else{
    FillBox(Win, FoeBody, FoeColor);
    Win.fillRect(Px(Foe.facing > 0 ? FoeBox.max.x - 16 : FoeBox.min.x + 6), Px(FoeBox.min.y + 14), 10, 6, Rgb(20, 20, 20));
  }
  const Player& Hero = Scene.player;
  Hitbox HeroBody = Hero.hitbox();
  AABB HeroBox = HeroBody.bounds();
  bool Blink = Hero.invulnerable > 0 && Hero.state != PlayerState::Dodge && static_cast<int>(Hero.invulnerable.raw() * 14) % 2 == 0;
  AttackPhase Phase = Hero.attackPhase();
  if(Phase == AttackPhase::Windup)
    OutlineBox(Win, Hero.attackArea(), Rgb(200, 220, 255));
  else if(Phase == AttackPhase::Active)
    FillBox(Win, Hero.attackArea(), Rgb(245, 245, 210));
  if(!Blink){
    Color HeroColor = Rgb(80, 150, 230);
    if(Hero.state == PlayerState::Dodge)
      HeroColor = Rgb(170, 215, 255);
    else if(Hero.state == PlayerState::Hurt)
      HeroColor = Rgb(230, 120, 120);
    else if(Hero.state == PlayerState::Parry)
      HeroColor = Hero.timer < Hero.rules.parryStance ? Rgb(255, 240, 120) : Rgb(150, 150, 110);
    else if(Hero.state == PlayerState::Block)
      HeroColor = Rgb(110, 190, 150);
    else if(Hero.state == PlayerState::Stagger)
      HeroColor = Rgb(190, 130, 230);
    else if(Hero.state == PlayerState::Dead)
      HeroColor = Rgb(90, 90, 100);
    FillBox(Win, HeroBody, HeroColor);
    Win.fillRect(Px(Hero.facing > 0 ? HeroBox.max.x - 9 : HeroBox.min.x + 3), Px(HeroBox.min.y + 8), 6, 5, Rgb(15, 15, 25));
  }
  if(Hero.state == PlayerState::Parry && Hero.timer < Hero.rules.parryStance)
    Win.drawCircle(Px(HeroBox.max.x - 12), Px(HeroBox.min.y + 24), 30, Rgb(255, 240, 120));
  if(Hero.state == PlayerState::Block)
    FillBox(Win, Hitbox::Rect(Hero.body.position.x + Hero.facing * 22, Hero.body.position.y, 8, 44).placed(Vector2(0, 0), 1), Rgb(110, 190, 150));
  if(Hero.parryFlash > 0)
    Win.drawCircle(Px(HeroBox.max.x), Px(HeroBox.min.y + 20), 12 + Px(Hero.parryFlash * 80), Rgb(255, 255, 255));
  if(Foe.parryFlash > 0)
    Win.drawCircle(Px(FoeBox.min.x + FoeBox.width() / 2), Px(FoeBox.min.y + 30), 24 + Px(Foe.parryFlash * 60), Rgb(255, 255, 255));
  for(const Spark& S : Scene.sparks){
    int Radius = 5 + static_cast<int>(S.age.raw() * 70);
    Win.fillCircle(Px(S.position.x), Px(S.position.y), Radius, S.onEnemy ? Rgb(255, 235, 140) : Rgb(255, 120, 100));
  }
  Win.resetView();
  DrawBar(Win, 16, 16, 240, 16, Hero.health / Hero.maxHealth, Rgb(80, 200, 110), "PLAYER");
  DrawBar(Win, 16, 40, 240, 8, Hero.meter.value / Hero.rules.staggerMax, Hero.meter.staggered() ? Rgb(230, 120, 255) : Rgb(190, 150, 70), "");
  DrawBar(Win, Win.width() - 16 - 360, 16, 360, 16, Foe.health / Foe.data.health, Rgb(210, 70, 60), Foe.data.name);
  DrawBar(Win, Win.width() - 16 - 360, 40, 360, 8, Foe.meter.value / Foe.data.ai.staggerMax, Foe.meter.staggered() ? Rgb(230, 120, 255) : Rgb(190, 150, 70), "");
  Win.drawText(16, Win.height() - 10, "Move: A/D   Jump: W/Space   Drop: S   Attack: Left mouse   Guard: Right mouse (tap = parry, hold = block)   Heavy: K/Middle mouse   Dodge: Shift   Door: F/Enter   Menu: Esc   Restart: R", Rgb(160, 165, 185));
  Win.drawText(Win.width() / 2 - static_cast<int>(Scene.level.name.size()) * 3, 20, Scene.level.name, Rgb(200, 205, 225));
  if(Scene.nearPortal())
    Win.drawText(Win.width() / 2 - 80, Win.height() / 2 + 60, "Press F or Enter to go through the door", Rgb(255, 240, 160));
  if(!Toast.empty())
    Win.drawText(Win.width() / 2 - static_cast<int>(Toast.size()) * 3, 90, Toast, Rgb(255, 240, 160));
  if(Debug){
    Win.setView(Cam.x.raw(), Cam.y.raw(), ViewScale(Win).raw());
    OutlineBox(Win, HeroBody, Rgb(80, 255, 120));
    OutlineBox(Win, FoeBody, Rgb(255, 80, 80));
    Win.resetView();
    Win.drawText(16, 62, "Player: " + PlayerStateName(Hero.state) + (Hero.body.onGround ? "  on ground" : "  in air"), Rgb(220, 220, 240));
    Win.drawText(Win.width() - 16 - 360, 62, "Enemy: " + EnemyStateName(Foe.state) + "  " + (Foe.currentAttack() != nullptr ? Foe.currentAttack()->name : string("-")) + (Foe.brain ? "  [AI]" : "  [classic]"), Rgb(220, 220, 240));
    if(Foe.brain){
      istringstream Lines(Foe.brain->explain());
      string Line;
      int Row = 0;
      while(getline(Lines, Line) && Row < 8)
        Win.drawText(Win.width() - 16 - 360, 80 + 14 * Row++, Line.substr(0, 60), Rgb(190, 200, 230));
    }
  }
  if(Scene.playerDead() || Scene.enemyDead()){
    string Message = Scene.playerDead() ? "YOU DIED  -  press R" : "ENEMY DEFEATED  -  press R";
    int X = Win.width() / 2 - static_cast<int>(Message.size()) * 3;
    Win.drawText(X, Win.height() / 2 - 40, Message, Rgb(255, 255, 255));
    Win.drawText(X + 1, Win.height() / 2 - 40, Message, Rgb(255, 255, 255));
  }
}
