#pragma once
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include "../../lib/Math/Math.h"
#include "../../engine/Hitbox.h"
#include "AI/AiParams.h"

// --- Attack data ---
/**
 * @brief Finds an asset folder when the program is started from another folder (for example from `build/`): tries the path as given, then one to three
 * levels up. If nothing exists the given path is returned unchanged.
 *
 * @param Path Folder such as `"assets/test_enemy"`.
 * @return The path that exists.
 */
inline string ResolveAssets(const string& Path){
  string Prefix;
  for(int Up = 0; Up < 4; Up++){
    if(filesystem::exists(Prefix + Path))
      return Prefix + Path;
    Prefix += "../";
  }
  return Path;
}

/**
 * @brief Returns the folder of an enemy: every enemy has its own folder `<assets>/enemies/<name>` with `enemy.ini` (data) and the sprite file.
 *
 * @param Assets Enemy asset folder, for example `"assets/test_enemy"`.
 * @param Name Name of the enemy, for example `"knight"`.
 * @return The path of the enemy folder.
 */
inline string EnemyFolder(const string& Assets, const string& Name){
  return Assets + "/enemies/" + Name;
}

/**
 * @brief Returns the path of the data file of an enemy.
 *
 * @param Assets Enemy asset folder.
 * @param Name Name of the enemy.
 * @return `<assets>/enemies/<name>/enemy.ini`.
 */
inline string EnemyFile(const string& Assets, const string& Name){
  return EnemyFolder(Assets, Name) + "/enemy.ini";
}

/**
 * @brief Lists the enemies that exist in an asset folder: every sub folder of `<assets>/enemies` that has an `enemy.ini`, sorted by name.
 *
 * @param Assets Enemy asset folder.
 * @return The names of the enemies, empty if there are none.
 */
inline vector<string> FindEnemyNames(const string& Assets){
  vector<string> Names;
  error_code Ignored;
  for(const filesystem::directory_entry& Entry : filesystem::directory_iterator(Assets + "/enemies", Ignored))
    if(Entry.is_directory() && filesystem::exists(Entry.path() / "enemy.ini"))
      Names.push_back(Entry.path().filename().string());
  sort(Names.begin(), Names.end());
  return Names;
}

/**
 * @brief One attack of the enemy, loaded from a `[attack Name]` section of the enemy data file.
 * Times are in seconds, lengths in world units. The attack box is centered at `(offsetX * facing, offsetY)` from the enemy center,
 * so `offsetX` is mirrored when the enemy turns around.
 */
struct EnemyAttackData{
  string name = "Attack";
  Double windup = 0.5;
  Double active = 0.15;
  Double recovery = 0.5;
  Double damage = 10;
  Double knockback = 200;
  Double offsetX = 50;
  Double offsetY = 0;
  Double width = 60;
  Double height = 40;
  Double minRange = 0;
  Double maxRange = 100;
  Double weight = 1;
  Hitbox hitbox;
  string family;
  Double parryMultiplier = 1;
  Double staggerBlock = 12;
  Double staggerParry = 4;
  Double staggerHit = -1;
  Double parryRecoil = 5;
  Double wobble = 1;
  Double lunge = 0;
  Double advance = 0;
  Double leap = 0;
  bool cancelable = false;

  /**
   * @brief Returns the key under which the AI stores what it learned about this attack: the family if there is one, otherwise the name.
   *
   * @return The attack key.
   */
  string key() const{
    return family.empty() ? name : family;
  }

  /**
   * @brief Returns the stagger the attack adds to a defender it hits (`staggerHit`, or 0.8 of the block value when not given).
   *
   * @return The hit buildup.
   */
  Double hitStagger() const{
    return staggerHit >= 0 ? staggerHit : staggerBlock * 0.8;
  }
};

// --- Movement data ---
/**
 * @brief A movement the enemy can choose, loaded from a `[move Name]` section. `radial` is the distance moved towards the player (negative moves away),
 * `tangential` is kept for 2D movement and is ignored by the side-scrolling test level, `duration` is in seconds.
 */
struct EnemyMoveData{
  string name = "Move";
  Double radial = 0;
  Double tangential = 0;
  Double duration = 0.4;
  Double jump = 0;
};

// --- Enemy data ---
/**
 * @brief Everything that describes the enemy, loaded from the `enemy.ini` of its folder (see `EnemyFolder`).
 */
struct EnemyData{
  string name = "Enemy";
  string sprite;
  Double health = 100;
  Double width = 48;
  Double height = 80;
  Double poise = 20;
  Double stunTime = 0.6;
  Double reactionTime = 0.4;
  int colorR = 200;
  int colorG = 70;
  int colorB = 60;
  vector<EnemyAttackData> attacks;
  vector<EnemyMoveData> moves;
  Hitbox bodyHitbox;
  EnemyAi ai;

  /**
   * @brief Returns a small built-in enemy with one attack, used when the data file cannot be loaded.
   *
   * @return The fallback enemy data.
   */
  static EnemyData fallback(){
    EnemyData Result;
    Result.attacks.push_back(EnemyAttackData());
    Result.finish();
    return Result;
  }

  /**
   * @brief Fills everything that was not given by the data file: attack hitboxes from `offsetX/offsetY/width/height`, the body hitbox from `width/height`,
   * the default movements and the AI parameters. `LoadEnemyData` calls it.
   */
  void finish(){
    if(bodyHitbox.empty())
      bodyHitbox = Hitbox::Rect(0, 0, width, height);
    for(EnemyAttackData& Attack : attacks)
      if(Attack.hitbox.empty())
        Attack.hitbox = Hitbox::Rect(Attack.offsetX, Attack.offsetY, Attack.width, Attack.height);
    if(moves.empty()){
      EnemyMoveData Back;
      Back.name = "step_back";
      Back.radial = -60;
      Back.duration = 0.35;
      EnemyMoveData Close;
      Close.name = "close_in";
      Close.radial = 80;
      Close.duration = 0.4;
      EnemyMoveData Dash;
      Dash.name = "dash_in";
      Dash.radial = 130;
      Dash.duration = 0.25;
      EnemyMoveData Hop;
      Hop.name = "hop_back";
      Hop.radial = -110;
      Hop.duration = 0.5;
      Hop.jump = 520;
      moves.push_back(Back);
      moves.push_back(Close);
      moves.push_back(Dash);
      moves.push_back(Hop);
    }
    Double Reach = 0;
    for(const EnemyAttackData& Attack : attacks)
      Reach = Max(Reach, Attack.hitbox.bounds().max.x);
    if(Reach > 0 && ai.referenceReach == 100)
      ai.referenceReach = Reach;
    ai.finish();
  }
};

inline string EnemyTrim(const string& Text){
  size_t First = Text.find_first_not_of(" \t\r\n");
  if(First == string::npos)
    return "";
  size_t Last = Text.find_last_not_of(" \t\r\n");
  return Text.substr(First, Last - First + 1);
}

inline bool EnemyParseNumber(const string& Text, Double& Out){
  if(Text.empty())
    return false;
  char* End = nullptr;
  double Value = strtod(Text.c_str(), &End);
  if(End == Text.c_str() || *End != '\0')
    return false;
  Out = Value;
  return true;
}

inline bool EnemyParseColor(const string& Text, int& R, int& G, int& B){
  int Parts[3] = {0, 0, 0};
  size_t Pos = 0;
  for(int i = 0; i < 3; i++){
    size_t Next = Text.find_first_not_of(" \t", Pos);
    if(Next == string::npos)
      return false;
    char* End = nullptr;
    long Value = strtol(Text.c_str() + Next, &End, 10);
    if(End == Text.c_str() + Next || Value < 0 || Value > 255)
      return false;
    Parts[i] = static_cast<int>(Value);
    Pos = End - Text.c_str();
  }
  R = Parts[0];
  G = Parts[1];
  B = Parts[2];
  return true;
}

inline bool EnemySetAttackValue(EnemyAttackData& Attack, const string& Key, const Double& Value){
  if(Key == "windup")
    Attack.windup = Value;
  else if(Key == "active")
    Attack.active = Value;
  else if(Key == "recovery")
    Attack.recovery = Value;
  else if(Key == "damage")
    Attack.damage = Value;
  else if(Key == "knockback")
    Attack.knockback = Value;
  else if(Key == "offsetX")
    Attack.offsetX = Value;
  else if(Key == "offsetY")
    Attack.offsetY = Value;
  else if(Key == "width")
    Attack.width = Value;
  else if(Key == "height")
    Attack.height = Value;
  else if(Key == "minRange")
    Attack.minRange = Value;
  else if(Key == "maxRange")
    Attack.maxRange = Value;
  else if(Key == "weight")
    Attack.weight = Value;
  else if(Key == "parryMultiplier")
    Attack.parryMultiplier = Value;
  else if(Key == "staggerBlock")
    Attack.staggerBlock = Value;
  else if(Key == "staggerParry")
    Attack.staggerParry = Value;
  else if(Key == "staggerHit")
    Attack.staggerHit = Value;
  else if(Key == "parryRecoil")
    Attack.parryRecoil = Value;
  else if(Key == "wobble")
    Attack.wobble = Value;
  else if(Key == "lunge")
    Attack.lunge = Value;
  else if(Key == "advance")
    Attack.advance = Value;
  else if(Key == "leap")
    Attack.leap = Value;
  else if(Key == "cancelable")
    Attack.cancelable = Value != 0;
  else
    return false;
  return true;
}

inline bool EnemySetEnemyValue(EnemyData& Data, const string& Key, const Double& Value){
  if(Key == "health")
    Data.health = Value;
  else if(Key == "width")
    Data.width = Value;
  else if(Key == "height")
    Data.height = Value;
  else if(Key == "poise")
    Data.poise = Value;
  else if(Key == "stunTime")
    Data.stunTime = Value;
  else if(Key == "reactionTime")
    Data.reactionTime = Value;
  else
    return false;
  return true;
}

inline bool EnemyParsePolygon(const string& Text, Polygon& Out){
  vector<Point> Points;
  size_t Pos = 0;
  while(Pos <= Text.size()){
    size_t Next = Text.find(';', Pos);
    string Part = EnemyTrim(Text.substr(Pos, Next == string::npos ? string::npos : Next - Pos));
    if(!Part.empty()){
      istringstream Stream(Part);
      double X, Y;
      if(!(Stream >> X >> Y))
        return false;
      Points.push_back(Point(X, Y));
    }
    if(Next == string::npos)
      break;
    Pos = Next + 1;
  }
  if(Points.size() < 3)
    return false;
  Out.vertices = Points;
  return true;
}

// --- Loading ---
/**
 * @brief Loads the enemy from an INI-like text file. Lines are `key = value`, sections are `[enemy]` and `[attack Name]`,
 * lines starting with `#` or `;` are comments. Unknown keys and bad numbers are reported as warnings and skipped.
 *
 * @param Path Path of the data file, for example `"assets/test_enemy/enemies/knight/enemy.ini"`.
 * @param Out Receives the loaded data. Left unchanged when the file cannot be opened.
 * @return `true` if the file was read and contains at least one attack, `false` otherwise.
 */
inline bool LoadEnemyData(const string& Path, EnemyData& Out){
  ifstream File(Path);
  if(!File){
    LogError("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Cannot open the enemy data file.", {DEBUG_VAR(Path)});
    return false;
  }
  EnemyData Data;
  int Section = 0;
  int LineNumber = 0;
  string Line;
  while(getline(File, Line)){
    LineNumber++;
    Line = EnemyTrim(Line);
    if(Line.empty() || Line[0] == '#' || Line[0] == ';')
      continue;
    if(Line[0] == '['){
      size_t Close = Line.find(']');
      if(Close == string::npos){
        LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Section header is not closed, line skipped.", {DEBUG_VAR(Path), DEBUG_VAR(LineNumber)});
        continue;
      }
      string Header = EnemyTrim(Line.substr(1, Close - 1));
      if(Header == "enemy")
        Section = 1;
      else if(Header == "ai")
        Section = 3;
      else if(Header.rfind("move", 0) == 0){
        Section = 4;
        EnemyMoveData Move;
        Move.name = EnemyTrim(Header.substr(4));
        if(Move.name.empty())
          Move.name = "Move" + to_string(Data.moves.size() + 1);
        Data.moves.push_back(Move);
      }
      else if(Header.rfind("attack", 0) == 0){
        Section = 2;
        EnemyAttackData Attack;
        Attack.name = EnemyTrim(Header.substr(6));
        if(Attack.name.empty())
          Attack.name = "Attack" + to_string(Data.attacks.size() + 1);
        Data.attacks.push_back(Attack);
      }
      else{
        Section = 0;
        LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Unknown section, its lines are skipped.", {DEBUG_VAR(Header), DEBUG_VAR(LineNumber)});
      }
      continue;
    }
    size_t Equals = Line.find('=');
    if(Equals == string::npos){
      LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Line has no '=', skipped.", {DEBUG_VAR(Line), DEBUG_VAR(LineNumber)});
      continue;
    }
    string Key = EnemyTrim(Line.substr(0, Equals));
    string Text = EnemyTrim(Line.substr(Equals + 1));
    if(Section == 0){
      LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Value outside of a known section, skipped.", {DEBUG_VAR(Key), DEBUG_VAR(LineNumber)});
      continue;
    }
    if(Section == 1 && Key == "name"){
      Data.name = Text;
      continue;
    }
    if(Section == 1 && Key == "sprite"){
      Data.sprite = Text;
      continue;
    }
    if(Section == 1 && Key == "color"){
      if(!EnemyParseColor(Text, Data.colorR, Data.colorG, Data.colorB))
        LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Color needs three numbers from 0 to 255.", {DEBUG_VAR(Text), DEBUG_VAR(LineNumber)});
      continue;
    }
    if((Section == 1 || Section == 2) && Key == "hitbox"){
      Polygon Shape;
      if(!EnemyParsePolygon(Text, Shape))
        LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "A hitbox needs at least 3 points written as 'x y; x y; x y'.", {DEBUG_VAR(Text), DEBUG_VAR(LineNumber)});
      else if(Section == 1)
        Data.bodyHitbox.add(Shape);
      else
        Data.attacks.back().hitbox.add(Shape);
      continue;
    }
    if(Section == 2 && Key == "family"){
      Data.attacks.back().family = Text;
      continue;
    }
    if(Section == 3 && (Key == "aCurve" || Key == "cCurve" || Key == "decayRate" || Key == "network")){
      if(Key == "network")
        Data.ai.network = Text;
      else if(!SetAiCurve(Data.ai, Key, Text))
        LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "The curve could not be read.", {DEBUG_VAR(Key), DEBUG_VAR(Text), DEBUG_VAR(LineNumber)});
      continue;
    }
    Double Value;
    if(!EnemyParseNumber(Text, Value)){
      LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Value is not a number, skipped.", {DEBUG_VAR(Key), DEBUG_VAR(Text), DEBUG_VAR(LineNumber)});
      continue;
    }
    bool Known = false;
    if(Section == 1)
      Known = EnemySetEnemyValue(Data, Key, Value);
    else if(Section == 2)
      Known = EnemySetAttackValue(Data.attacks.back(), Key, Value);
    else if(Section == 3)
      Known = SetAiValue(Data.ai, Key, Value);
    else if(Key == "radial")
      Known = (Data.moves.back().radial = Value, true);
    else if(Key == "tangential")
      Known = (Data.moves.back().tangential = Value, true);
    else if(Key == "duration")
      Known = (Data.moves.back().duration = Value, true);
    else if(Key == "jump")
      Known = (Data.moves.back().jump = Value, true);
    if(!Known)
      LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Unknown key, skipped.", {DEBUG_VAR(Key), DEBUG_VAR(LineNumber)});
  }
  if(Data.attacks.empty()){
    LogError("EnemyData.h", "LoadEnemyData(string, EnemyData)", "The enemy has no attacks.", {DEBUG_VAR(Path)});
    return false;
  }
  Data.finish();
  if(!Data.ai.validate())
    LogWarning("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Some AI parameters are invalid, the enemy may behave oddly.", {DEBUG_VAR(Path)});
  LogInfo("EnemyData.h", "LoadEnemyData(string, EnemyData)", "Enemy data loaded.", {MakeVar("name", Data.name), MakeVar("attacks", Data.attacks.size()), MakeVar("moves", Data.moves.size()), MakeVar("bodyPieces", Data.bodyHitbox.size())});
  Out = Data;
  return true;
}
