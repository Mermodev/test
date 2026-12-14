// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <fstream>
#include <filesystem>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "../lib/Math/Math.h"
#include "../engine/Hitbox.h"

// --- Objects ---
/**
 * @brief What an object does in a level.
 * `Solid` blocks the body, `Platform` is a one way platform (jump up through it, land on top, hold down to drop), `Portal` takes the player to another level,
 * `PlayerStart` and `EnemyStart` mark where they start (they stand on the bottom edge of the object), `Decor` is only drawn.
 */
enum class ObjectKind{
  Solid,
  Platform,
  Portal,
  PlayerStart,
  EnemyStart,
  Decor
};

/**
 * @brief A kind of thing that can be placed in a level, loaded from an `.obj` file of the objects folder.
 * Sizes are in tiles, `thickness` (platforms) is in world units.
 *
 * The file format:
 * @code
 * [object]
 * kind = solid          (solid, platform, portal, playerStart, enemyStart or decor)
 * size = 1 1            (tiles, a placement can repeat it)
 * color = 72 76 96
 * edge = 118 124 150    (optional light line along the top)
 * thickness = 16        (platforms only)
 * @endcode
 */
struct ObjectDef{
  string name = "stone";
  ObjectKind kind = ObjectKind::Solid;
  Double width = 1;
  Double height = 1;
  int colorR = 72, colorG = 76, colorB = 96;
  bool hasEdge = false;
  int edgeR = 118, edgeG = 124, edgeB = 150;
  Double thickness = 16;
};

/**
 * @brief One placed object of a level: its definition, the area it covers in world units and, for portals, where it leads.
 * `target` is the id of the level (the file name without `.dat`), `spawn` the name of the start object in that level (default `start`), `name` names a start object.
 */
struct Prop{
  ObjectDef def;
  AABB box;
  string target;
  string spawn;
  string name;
  bool exposed = false;
};

// --- Level ---
/**
 * @brief A level made of placed objects. It is built from a `level.dat` file (`LoadLevel`), from text rows (`Level(rows)`: `#` solid, `=` platform, `.` empty,
 * `P` player start, `E` enemy start) or it is the built-in arena (`Level()`).
 * Solid objects become hitboxes, platforms become one way tops, and the exposed top of every solid also becomes a standing surface for the enemy.
 */
struct Level{
  // --- Data ---
  string id;
  string name = "Arena";
  string enemy;
  int backR = 26, backG = 28, backB = 38;
  Double tile = 32;
  Double sizeX = 0;
  Double sizeY = 0;
  vector<Prop> props;
  vector<Hitbox> solids;
  vector<AABB> platforms;
  vector<AABB> tops;
  Vector2 playerFeet;
  Vector2 enemyFeet;
  map<string, Vector2> spawns;

  // --- Constructors ---
  /**
   * @brief Builds the built-in arena.
   */
  Level(){
    buildRows(defaultRows());
  }

  /**
   * @brief Builds a level from text rows.
   *
   * @param Rows Rows of equal length, see the description of `Level`.
   */
  explicit Level(const vector<string>& Rows){
    buildRows(Rows);
  }

  // --- Building ---
  /**
   * @brief Removes everything and sets the size of the level.
   *
   * @param Columns Width in tiles.
   * @param Rows Height in tiles.
   */
  void clear(int Columns, int Rows){
    props.clear();
    solids.clear();
    platforms.clear();
    tops.clear();
    spawns.clear();
    sizeX = Double(Columns) * tile;
    sizeY = Double(Rows) * tile;
  }

  /**
   * @brief Places an object. Call `finish` after the last one.
   *
   * @param Def What to place.
   * @param Column Tile column of the left edge.
   * @param Row Tile row of the top edge.
   * @param RepeatX How many times the object repeats to the right (it becomes one wide object).
   * @param RepeatY How many times the object repeats downwards.
   * @return The placed prop, so the caller can set `target`, `spawn` and `name`.
   */
  Prop& place(const ObjectDef& Def, int Column, int Row, int RepeatX = 1, int RepeatY = 1){
    Prop P;
    P.def = Def;
    Double X = Double(Column) * tile;
    Double Y = Double(Row) * tile;
    Double W = Def.width * tile * Double(RepeatX);
    Double H = Def.kind == ObjectKind::Platform ? Def.thickness : Def.height * tile * Double(RepeatY);
    P.box = AABB(Point(X, Y), Point(X + W, Y + H));
    props.push_back(P);
    return props.back();
  }

  /**
   * @brief Builds hitboxes, platform tops, surfaces and start points from the placed objects.
   */
  void finish(){
    solids.clear();
    platforms.clear();
    tops.clear();
    spawns.clear();
    bool FoundPlayer = false;
    bool FoundEnemy = false;
    vector<AABB> Blocks;
    for(const Prop& P : props)
      if(P.def.kind == ObjectKind::Solid)
        Blocks.push_back(P.box);
    for(Prop& P : props){
      const AABB& B = P.box;
      Vector2 Feet((B.min.x + B.max.x) / 2, B.max.y);
      if(P.def.kind == ObjectKind::Solid){
        solids.push_back(Hitbox(B));
        vector<pair<Double, Double>> Free = {{B.min.x, B.max.x}};
        for(const AABB& O : Blocks){
          if(!(O.min.y < B.min.y && O.max.y >= B.min.y) || O.max.x <= B.min.x || O.min.x >= B.max.x)
            continue;
          vector<pair<Double, Double>> Next;
          for(const pair<Double, Double>& Piece : Free){
            if(O.max.x <= Piece.first || O.min.x >= Piece.second){
              Next.push_back(Piece);
              continue;
            }
            if(O.min.x > Piece.first)
              Next.push_back({Piece.first, O.min.x});
            if(O.max.x < Piece.second)
              Next.push_back({O.max.x, Piece.second});
          }
          Free = Next;
        }
        P.exposed = !Free.empty();
        for(const pair<Double, Double>& Piece : Free)
          tops.push_back(AABB(Point(Piece.first, B.min.y), Point(Piece.second, B.min.y)));
      }
      else if(P.def.kind == ObjectKind::Platform){
        platforms.push_back(B);
        tops.push_back(AABB(Point(B.min.x, B.min.y), Point(B.max.x, B.min.y)));
        P.exposed = true;
      }
      else if(P.def.kind == ObjectKind::PlayerStart){
        string Key = P.name.empty() ? string("start") : P.name;
        spawns[Key] = Feet;
        if(!FoundPlayer || Key == "start"){
          playerFeet = Feet;
          FoundPlayer = true;
        }
      }
      else if(P.def.kind == ObjectKind::EnemyStart && !FoundEnemy){
        enemyFeet = Feet;
        FoundEnemy = true;
      }
    }
    if(!FoundPlayer){
      LogWarning("Level.h", "Level::finish()", "The level has no player start, the player starts near the left.", {MakeVar("level", name)});
      playerFeet = Vector2(tile * 3, height() - tile);
    }
    if(!FoundEnemy){
      LogWarning("Level.h", "Level::finish()", "The level has no enemy start, the enemy starts near the right.", {MakeVar("level", name)});
      enemyFeet = Vector2(width() - tile * 4, height() - tile);
    }
    if(spawns.find("start") == spawns.end())
      spawns["start"] = playerFeet;
  }

  // --- Queries ---
  /**
   * @brief Returns the width of the level in world units.
   *
   * @return The width.
   */
  Double width() const{
    return sizeX;
  }

  /**
   * @brief Returns the height of the level in world units.
   *
   * @return The height.
   */
  Double height() const{
    return sizeY;
  }

  /**
   * @brief Returns the solid hitboxes that are close to an area, so physics only tests what matters.
   *
   * @param Area Area of interest, for example a body box.
   * @return The solid hitboxes touching the area grown by one tile.
   */
  vector<Hitbox> solidsNear(const AABB& Area) const{
    vector<Hitbox> Result;
    AABB Grown = Area.expanded(tile);
    for(const Hitbox& Solid : solids)
      if(Solid.bounds().overlaps(Grown))
        Result.push_back(Solid);
    return Result;
  }

  /**
   * @brief Returns the place where the player stands when entering through a named start object.
   *
   * @param Spawn Name of the start object, empty or unknown means `start`.
   * @return The feet position.
   */
  Vector2 spawnFeet(const string& Spawn) const{
    map<string, Vector2>::const_iterator It = spawns.find(Spawn.empty() ? string("start") : Spawn);
    return It == spawns.end() ? playerFeet : It->second;
  }

  /**
   * @brief Finds the portal that overlaps an area.
   *
   * @param Area Area of interest, for example the player's box.
   * @return The portal prop, `nullptr` if the area touches none.
   */
  const Prop* portalAt(const AABB& Area) const{
    for(const Prop& P : props)
      if(P.def.kind == ObjectKind::Portal && P.box.overlaps(Area))
        return &P;
    return nullptr;
  }

  /**
   * @brief Returns the built-in level rows: a wide level (96 by 24 tiles, much bigger than the screen) with a floor, walls and platforms placed like stairs and islands.
   *
   * @return The rows of the level.
   */
  static vector<string> defaultRows(){
    const int Columns = 96, Rows = 24;
    vector<string> Map(Rows, string(Columns, '.'));
    for(int c = 0; c < Columns; c++){
      Map[0][c] = '#';
      Map[Rows - 1][c] = '#';
    }
    for(int r = 0; r < Rows; r++){
      Map[r][0] = '#';
      Map[r][Columns - 1] = '#';
    }
    auto Platform = [&](int Row, int From, int To){
      for(int c = From; c <= To; c++)
        Map[Row][c] = '=';
    };
    Platform(20, 6, 14);
    Platform(17, 12, 20);
    Platform(14, 18, 28);
    Platform(20, 30, 44);
    Platform(17, 38, 46);
    Platform(14, 46, 56);
    Platform(11, 54, 62);
    Platform(20, 58, 72);
    Platform(17, 68, 78);
    Platform(14, 76, 88);
    Platform(11, 84, 92);
    Map[22][4] = 'P';
    Map[22][36] = 'E';
    return Map;
  }

private:
  void buildRows(const vector<string>& Rows){
    size_t Longest = 0;
    for(const string& Row : Rows)
      Longest = max(Longest, Row.size());
    clear(static_cast<int>(Longest), static_cast<int>(Rows.size()));
    ObjectDef Stone;
    ObjectDef Plank;
    Plank.name = "plank";
    Plank.kind = ObjectKind::Platform;
    Plank.colorR = 86;
    Plank.colorG = 98;
    Plank.colorB = 128;
    Plank.hasEdge = true;
    Plank.edgeR = 140;
    Plank.edgeG = 156;
    Plank.edgeB = 196;
    Stone.hasEdge = true;
    ObjectDef PlayerMark;
    PlayerMark.kind = ObjectKind::PlayerStart;
    ObjectDef EnemyMark;
    EnemyMark.kind = ObjectKind::EnemyStart;
    for(size_t r = 0; r < Rows.size(); r++){
      string Row = Rows[r];
      if(Row.size() != Longest){
        LogWarning("Level.h", "Level::buildRows(vector<string>)", "A row is shorter than the longest one, it is filled with empty tiles.", {MakeVar("row", r), MakeVar("size", Row.size()), MakeVar("longest", Longest)});
        Row.resize(Longest, '.');
      }
      size_t c = 0;
      while(c < Longest){
        char Cell = Row[c];
        if(Cell == 'P' || Cell == 'E'){
          place(Cell == 'P' ? PlayerMark : EnemyMark, static_cast<int>(c), static_cast<int>(r));
          c++;
          continue;
        }
        if(Cell != '#' && Cell != '='){
          c++;
          continue;
        }
        size_t Stop = c;
        while(Stop < Longest && Row[Stop] == Cell)
          Stop++;
        place(Cell == '#' ? Stone : Plank, static_cast<int>(c), static_cast<int>(r), static_cast<int>(Stop - c));
        c = Stop;
      }
    }
    finish();
  }
};

// --- Loading ---
inline string LevelTrim(const string& Text){
  size_t A = Text.find_first_not_of(" \t\r\n");
  if(A == string::npos)
    return string();
  return Text.substr(A, Text.find_last_not_of(" \t\r\n") - A + 1);
}

/**
 * @brief Loads an object definition from an `.obj` file (the format is described at `ObjectDef`).
 *
 * @param Path Path of the file.
 * @param Out Receives the object, its name is the file name without the extension. Left unchanged on failure.
 * @return `true` if the file was read.
 */
inline bool LoadObject(const string& Path, ObjectDef& Out){
  ifstream File(Path);
  if(!File){
    LogError("Level.h", "LoadObject(string, ObjectDef)", "Cannot open the object file.", {MakeVar("path", Path)});
    return false;
  }
  ObjectDef Def;
  Def.name = filesystem::path(Path).stem().string();
  string Line;
  int LineNumber = 0;
  while(getline(File, Line)){
    LineNumber++;
    Line = LevelTrim(Line);
    if(Line.empty() || Line[0] == '#' || Line[0] == '[')
      continue;
    size_t Equals = Line.find('=');
    if(Equals == string::npos){
      LogWarning("Level.h", "LoadObject(string, ObjectDef)", "Line has no '=', skipped.", {MakeVar("path", Path), MakeVar("line", LineNumber)});
      continue;
    }
    string Key = LevelTrim(Line.substr(0, Equals));
    istringstream Words(LevelTrim(Line.substr(Equals + 1)));
    string Text = LevelTrim(Line.substr(Equals + 1));
    if(Key == "kind"){
      if(Text == "solid")
        Def.kind = ObjectKind::Solid;
      else if(Text == "platform")
        Def.kind = ObjectKind::Platform;
      else if(Text == "portal")
        Def.kind = ObjectKind::Portal;
      else if(Text == "playerStart")
        Def.kind = ObjectKind::PlayerStart;
      else if(Text == "enemyStart")
        Def.kind = ObjectKind::EnemyStart;
      else if(Text == "decor")
        Def.kind = ObjectKind::Decor;
      else
        LogWarning("Level.h", "LoadObject(string, ObjectDef)", "Unknown kind, the object stays solid.", {MakeVar("kind", Text), MakeVar("line", LineNumber)});
    }
    else if(Key == "size"){
      double W = 1, H = 1;
      Words >> W >> H;
      Def.width = W;
      Def.height = H;
    }
    else if(Key == "color")
      Words >> Def.colorR >> Def.colorG >> Def.colorB;
    else if(Key == "edge"){
      Def.hasEdge = static_cast<bool>(Words >> Def.edgeR >> Def.edgeG >> Def.edgeB);
    }
    else if(Key == "thickness"){
      double T = 16;
      Words >> T;
      Def.thickness = T;
    }
    else
      LogWarning("Level.h", "LoadObject(string, ObjectDef)", "Unknown key, skipped.", {MakeVar("key", Key), MakeVar("line", LineNumber)});
  }
  Out = Def;
  return true;
}

/**
 * @brief Loads a level from a `level.dat` file and the objects it uses. Lines are `key = value` in `[level]` (`name`, `size` in tiles, `enemy`, `background`) and
 * `place <object> <column> <row> [repeatX [repeatY]] [name=..] [to=<level id>] [spawn=<start name>]`. `#` starts a comment.
 * Every object is read from `<Objects>/<object>.obj`. The level id is the file name without `.dat`.
 *
 * @code
 * [level]
 * name = Training Ground
 * size = 96 24
 * enemy = knight
 * place stone 0 23 96 1
 * place door 92 21 to=crypt spawn=start
 * @endcode
 *
 * @param File Path of the `.dat` file.
 * @param Objects Folder with the `.obj` files.
 * @param Out Receives the level. Left unchanged on failure.
 * @return `true` if the file was read and has a size.
 */
inline bool LoadLevel(const string& File, const string& Objects, Level& Out){
  ifstream In(File);
  if(!In){
    LogError("Level.h", "LoadLevel(string, string, Level)", "Cannot open the level file.", {MakeVar("path", File)});
    return false;
  }
  Level Result;
  Result.clear(0, 0);
  Result.id = filesystem::path(File).stem().string();
  Result.name = Result.id;
  map<string, ObjectDef> Known;
  string Line;
  int LineNumber = 0;
  int Columns = 0, Rows = 0;
  while(getline(In, Line)){
    LineNumber++;
    Line = LevelTrim(Line);
    if(Line.empty() || Line[0] == '#' || Line[0] == '[')
      continue;
    if(Line.rfind("place ", 0) == 0){
      istringstream Words(Line.substr(6));
      string Object;
      int Column = 0, Row = 0;
      Words >> Object >> Column >> Row;
      if(Object.empty() || Words.fail()){
        LogWarning("Level.h", "LoadLevel(string, string, Level)", "A place line is 'place <object> <column> <row> [repeatX [repeatY]]', skipped.", {MakeVar("line", LineNumber)});
        continue;
      }
      if(Known.find(Object) == Known.end()){
        ObjectDef Def;
        if(!LoadObject(Objects + "/" + Object + ".obj", Def)){
          LogWarning("Level.h", "LoadLevel(string, string, Level)", "The object is missing, the placement is skipped.", {MakeVar("object", Object), MakeVar("line", LineNumber)});
          continue;
        }
        Known[Object] = Def;
      }
      int Repeat[2] = {1, 1};
      int Counted = 0;
      string Word;
      string Target, Spawn, Name;
      while(Words >> Word){
        size_t Equals = Word.find('=');
        if(Equals == string::npos){
          if(Counted < 2)
            Repeat[Counted++] = max(1, atoi(Word.c_str()));
          continue;
        }
        string Key = Word.substr(0, Equals);
        string Value = Word.substr(Equals + 1);
        if(Key == "to")
          Target = Value;
        else if(Key == "spawn")
          Spawn = Value;
        else if(Key == "name")
          Name = Value;
        else
          LogWarning("Level.h", "LoadLevel(string, string, Level)", "Unknown option, skipped.", {MakeVar("key", Key), MakeVar("line", LineNumber)});
      }
      if(Rows == 0){
        LogWarning("Level.h", "LoadLevel(string, string, Level)", "'size' must come before the first 'place', the placement is skipped.", {MakeVar("line", LineNumber)});
        continue;
      }
      Prop& P = Result.place(Known[Object], Column, Row, Repeat[0], Repeat[1]);
      P.target = Target;
      P.spawn = Spawn;
      P.name = Name;
      continue;
    }
    size_t Equals = Line.find('=');
    if(Equals == string::npos){
      LogWarning("Level.h", "LoadLevel(string, string, Level)", "Line skipped.", {MakeVar("line", LineNumber)});
      continue;
    }
    string Key = LevelTrim(Line.substr(0, Equals));
    string Text = LevelTrim(Line.substr(Equals + 1));
    istringstream Words(Text);
    if(Key == "name")
      Result.name = Text;
    else if(Key == "enemy")
      Result.enemy = Text;
    else if(Key == "size"){
      Words >> Columns >> Rows;
      Result.clear(Columns, Rows);
    }
    else if(Key == "background")
      Words >> Result.backR >> Result.backG >> Result.backB;
    else
      LogWarning("Level.h", "LoadLevel(string, string, Level)", "Unknown key, skipped.", {MakeVar("key", Key), MakeVar("line", LineNumber)});
  }
  if(Columns <= 0 || Rows <= 0){
    LogError("Level.h", "LoadLevel(string, string, Level)", "The level has no valid 'size = columns rows'.", {MakeVar("path", File)});
    return false;
  }
  Result.finish();
  LogInfo("Level.h", "LoadLevel(string, string, Level)", "Level loaded.", {MakeVar("id", Result.id), MakeVar("objects", Result.props.size())});
  Out = Result;
  return true;
}

/**
 * @brief Lists the level ids (the `.dat` file names without the extension) in a folder, sorted.
 *
 * @param Folder Folder with the level files.
 * @return The ids, empty if there are none.
 */
inline vector<string> FindLevelIds(const string& Folder){
  vector<string> Ids;
  error_code Ignored;
  for(const filesystem::directory_entry& Entry : filesystem::directory_iterator(Folder, Ignored))
    if(Entry.path().extension() == ".dat")
      Ids.push_back(Entry.path().stem().string());
  sort(Ids.begin(), Ids.end());
  return Ids;
}
