// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <chrono>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <thread>
#include <string>
#include "../lib/Math/Math.h"
#include "../game/enemy/Enemy.h"
#include "../game/Sprite.h"
#include "Level.h"
#include "World.h"
#include "Input.h"
#include "Window.h"
#include "Renderer.h"
#include "Menu.h"

// --- Options ---
/**
 * @brief Settings of a run, filled from the command line in `main.cpp`.
 * `assets` is the folder with the enemy data, `demo` lets a simple bot play, `maxFrames` stops after that many steps (-1 means never),
 * `shot` is a PPM file written at the end, `debug` starts with hitboxes visible,
 * `content` is the folder with `levels/*.dat` and `objects/*.obj`, `level` the level id to start in (empty means the first one), `ai` turns the adaptive brain on,
 * `enemy` is the enemy type (a folder of `<assets>/enemies`, empty means the one the level names), `profile` is the file of the learned player profile (empty means
 * `saves/profile_<enemy>.txt`, it is loaded at the start and saved after every fight, `none` turns saving off) and `network` the decision network weights.
 */
struct GameOptions{
  string assets = "assets/test_enemy";
  string content = "assets";
  string level;
  bool demo = false;
  int maxFrames = -1;
  string shot;
  bool debug = false;
  bool menu = false;
  int width = 960;
  int height = 544;
  bool ai = true;
  string enemy;
  string profile;
  string network;
};

// --- Input ---
/**
 * @brief Turns the keyboard state of a window into the game's `InputState`.
 *
 * @param Win Window to read.
 * @return Input of this frame.
 */
inline InputState ReadInput(const GameWindow& Win){
  InputState In;
  auto Map = [&](Action Which, Key First, Key Second, Key Third){
    bool Held = Win.keyDown(First) || Win.keyDown(Second) || Win.keyDown(Third);
    bool Pressed = Win.keyPressed(First) || Win.keyPressed(Second) || Win.keyPressed(Third);
    if(Held || Pressed)
      In.set(Which, Pressed);
  };
  Map(Action::Left, Key::Left, Key::A, Key::A);
  Map(Action::Right, Key::Right, Key::D, Key::D);
  Map(Action::Jump, Key::Up, Key::W, Key::Space);
  Map(Action::Attack, Key::J, Key::Z, Key::Z);
  Map(Action::Heavy, Key::K, Key::X, Key::X);
  Map(Action::Dodge, Key::L, Key::C, Key::Shift);
  Map(Action::Parry, Key::U, Key::V, Key::E);
  Map(Action::Block, Key::I, Key::B, Key::Q);
  Map(Action::Down, Key::Down, Key::S, Key::S);
  Map(Action::Restart, Key::R, Key::R, Key::R);
  Map(Action::Debug, Key::F1, Key::F1, Key::F1);
  Map(Action::Interact, Key::F, Key::Enter, Key::F);
  if(Win.mousePressed(0))
    In.set(Action::Attack, true);
  else if(Win.mouseHeld(0))
    In.set(Action::Attack);
  if(Win.mousePressed(1))
    In.set(Action::Heavy, true);
  if(Win.mousePressed(2)){
    In.set(Action::Parry, true);
    In.set(Action::Block, true);
  }
  else if(Win.mouseHeld(2))
    In.set(Action::Block);
  return In;
}

/**
 * @brief A very simple bot used by `--demo`: walks to the enemy, attacks, and dodges away when an attack is about to land.
 *
 * @param Scene The world to look at.
 * @return Input of this step.
 */
inline InputState DemoInput(const World& Scene){
  InputState In;
  if(!Scene.player.alive() || !Scene.enemy.alive()){
    In.set(Action::Restart, true);
    return In;
  }
  Double Dx = Scene.enemy.position.x - Scene.player.body.position.x;
  Double Dist = Abs(Dx);
  bool Right = Dx > 0;
  bool Threat = (Scene.enemy.state == EnemyState::Windup && Scene.enemy.progress() > 0.55) || Scene.enemy.state == EnemyState::Active;
  if(Dist > 100){
    In.set(Right ? Action::Right : Action::Left);
    return In;
  }
  if(Threat && Scene.player.state == PlayerState::Free){
    int Swing = Scene.enemy.swing + (Scene.enemy.state == EnemyState::Windup ? 1 : 0);
    int Pick = (Swing * 7 + 3) % 5;
    bool Close = Scene.enemy.state == EnemyState::Active || Scene.enemy.timer < 0.09;
    if(Pick <= 1 && Close){
      In.set(Action::Parry, true);
      return In;
    }
    if(Pick == 2){
      In.set(Action::Block);
      return In;
    }
    if(Pick == 3 && Scene.player.dodgeCooldown <= 0){
      In.set(Right ? Action::Left : Action::Right);
      In.set(Action::Dodge, true);
      return In;
    }
  }
  if(Scene.player.state == PlayerState::Block && Threat){
    In.set(Action::Block);
    return In;
  }
  if(Scene.player.state == PlayerState::Free && !Threat){
    int Step = static_cast<int>(Scene.time.raw() * 60);
    if(Step % 20 == 0)
      In.set(Scene.enemy.state == EnemyState::Recovery ? Action::Heavy : Action::Attack, true);
    if(Dist > 80)
      In.set(Right ? Action::Right : Action::Left);
  }
  return In;
}

// --- Game ---
/**
 * @brief The test game: opens the window, loads the enemy and runs the fixed 60 step loop until the window is closed.
 * Esc opens the pause menu (resolution, full screen, enemy type, debug info, log types). F1 debug info, F2 F3 F4 info, warning and error logs, F11 full screen.
 */
class Game{
public:
  /**
   * @brief Builds the game.
   *
   * @param _options Settings of the run.
   */
  explicit Game(const GameOptions& _options) : options(_options) {}

  /**
   * @brief Runs the game.
   *
   * @return 0 on a normal exit, 1 if the window could not be opened.
   */
  int run(){
    options.assets = ResolveAssets(options.assets);
    options.content = ResolveAssets(options.content);
    enemies = FindEnemyNames(options.assets);
    if(enemies.empty())
      enemies.push_back("knight");
    levels = FindLevelIds(options.content + "/levels");
    string Wanted = options.enemy;
    enterLevel(options.level.empty() && !levels.empty() ? levels[0] : options.level, "start", Wanted);
    GameWindow Win;
    if(!Win.open(options.width, options.height, "Enemy test (temporary)"))
      return 1;
    LogInfo("Game.h", "Game::run()", "Started. Esc opens the menu.");
    bool Debug = options.debug;
    bool Saved = false;
    menuOpen = options.menu;
    const Double Dt = Double(1) / 60;
    Double Accumulator = 0;
    int Steps = 0;
    int MenuFrames = 0;
    Camera Cam;
    auto Last = chrono::steady_clock::now();
    auto NextFrame = Last;
    bool Quit = false;
    while(!Win.shouldClose() && !Quit){
      Win.pollEvents();
      Double Frame = Min(Double(chrono::duration<double>(chrono::steady_clock::now() - Last).count()), Double(0.1));
      Last = chrono::steady_clock::now();
      if(Win.keyPressed(Key::Escape) && !options.demo)
        menuOpen = !menuOpen;
      if(Win.keyPressed(Key::F1))
        Debug = !Debug;
      if(Win.keyPressed(Key::F2))
        toggleLog(0);
      if(Win.keyPressed(Key::F3))
        toggleLog(1);
      if(Win.keyPressed(Key::F4))
        toggleLog(2);
      if(Win.keyPressed(Key::F11))
        Win.setFullscreen(!Win.isFullscreen());
      if(toast > 0)
        toast -= Frame;
      if(menuOpen){
        vector<MenuItem> Items = menuItems(Win, Debug);
        int Count = static_cast<int>(Items.size());
        int Over = MenuHit(Win, Count, Win.mouseXPos(), Win.mouseYPos());
        if(Over >= 0 && (Win.mouseXPos() != lastMouseX || Win.mouseYPos() != lastMouseY))
          selected = Over;
        lastMouseX = Win.mouseXPos();
        lastMouseY = Win.mouseYPos();
        if(Win.keyPressed(Key::Up) || Win.keyPressed(Key::W))
          selected = (selected + Count - 1) % Count;
        if(Win.keyPressed(Key::Down) || Win.keyPressed(Key::S))
          selected = (selected + 1) % Count;
        int Move = (Win.keyPressed(Key::Right) || Win.keyPressed(Key::D) ? 1 : 0) - (Win.keyPressed(Key::Left) || Win.keyPressed(Key::A) ? 1 : 0);
        bool Activate = Win.keyPressed(Key::Enter) || Win.keyPressed(Key::Space);
        if(Win.mousePressed(0) && Over >= 0){
          selected = Over;
          Move = Items[Over].changes ? 1 : 0;
          Activate = !Items[Over].changes;
        }
        if(Items[selected].enabled && (Move != 0 || Activate))
          useMenuItem(selected, Move, Win, Debug, Quit);
        Accumulator = 0;
      }
      else{
        InputState In = options.demo ? DemoInput(*Scene) : ReadInput(Win);
        Accumulator += Frame;
        while(Accumulator >= Dt){
          Scene->step(Dt, In);
          if(!Scene->travelTo.empty()){
            string To = Scene->travelTo, Spawn = Scene->travelSpawn;
            enterLevel(To, Spawn, string());
            Cam.placed = false;
            Saved = false;
            In = InputState();
            break;
          }
          if(Scene->committed && !Saved && saving){
            Saved = true;
            Store->save(profile);
            LogInfo("Game.h", "Game::run()", "The fight is over, the learned profile was saved.", {MakeVar("file", profile), MakeVar("fights", Store->fights)});
          }
          if(!Scene->committed)
            Saved = false;
          In.clearPressed();
          Accumulator -= Dt;
          Steps++;
          if(options.demo)
            In = DemoInput(*Scene);
        }
      }
      UpdateCamera(Cam, Win, *Scene, Frame);
      DrawWorld(Win, *Scene, Debug, Cam, toast > 0 ? toastText : string(), &sprite);
      if(menuOpen)
        DrawMenu(Win, menuItems(Win, Debug), selected);
      Win.present();
      if(options.maxFrames >= 0 && (Steps >= options.maxFrames || (menuOpen && ++MenuFrames > 30)))
        break;
      NextFrame += chrono::microseconds(16667);
      if(NextFrame < chrono::steady_clock::now())
        NextFrame = chrono::steady_clock::now();
      this_thread::sleep_until(NextFrame);
    }
    if(saving && !Scene->committed)
      LogInfo("Game.h", "Game::run()", "The fight in progress was not finished, it is not learned from.");
    if(!options.shot.empty() && Win.savePpm(options.shot))
      LogInfo("Game.h", "Game::run()", "Saved a screenshot.", {MakeVar("file", options.shot)});
    return 0;
  }

private:
  GameOptions options;
  vector<string> enemies;
  vector<string> levels;
  Level current;
  SpriteSheet sprite;
  unique_ptr<World> Scene;
  shared_ptr<ModelStore> Store;
  string profile;
  bool saving = false;
  bool menuOpen = false;
  int selected = 0;
  int resolution = 0;
  int lastMouseX = -1;
  int lastMouseY = -1;
  Double toast = 0;
  string toastText;

  static const vector<pair<int, int>>& Resolutions(){
    static const vector<pair<int, int>> List = {{960, 544}, {1280, 720}, {1600, 900}, {1920, 1080}};
    return List;
  }

  void say(const string& Text){
    toastText = Text;
    toast = 2;
  }

  void toggleLog(int Type){
    static const char* Names[3] = {"Info", "Warning", "Error"};
    if(!IsLogTypeCompiled(Type)){
      say(string(Names[Type]) + " logs were removed at compile time, they cannot be turned on");
      return;
    }
    bool Now = !IsLogTypeEnabled(Type);
    SetLogTypeEnabled(Type, Now);
    say(string(Names[Type]) + " logs " + (Now ? "on" : "off"));
  }

  void enterLevel(const string& Id, const string& Spawn, const string& Wanted){
    Level Loaded;
    if(!Id.empty() && LoadLevel(options.content + "/levels/" + Id + ".dat", options.content + "/objects", Loaded)){
      current = Loaded;
      LogInfo("Game.h", "Game::enterLevel", "Entered a level.", {MakeVar("level", Id), MakeVar("spawn", Spawn)});
    }
    else{
      LogWarning("Game.h", "Game::enterLevel", "Using the built-in arena.", {MakeVar("level", Id), MakeVar("content", options.content)});
      current = Level();
    }
    string Name = Wanted;
    if(Name.empty() && !current.enemy.empty())
      Name = current.enemy;
    if(Name.empty())
      Name = options.enemy.empty() ? enemies[0] : options.enemy;
    if(find(enemies.begin(), enemies.end(), Name) == enemies.end()){
      LogWarning("Game.h", "Game::enterLevel", "The enemy does not exist, the first one is used.", {MakeVar("enemy", Name)});
      Name = enemies[0];
    }
    build(Name);
    Scene->player.reset(current.spawnFeet(Spawn));
  }

  void build(const string& Name){
    if(saving && Store)
      Store->save(profile);
    options.enemy = Name;
    EnemyData Data = EnemyData::fallback();
    if(!LoadEnemyData(EnemyFile(options.assets, Name), Data))
      LogWarning("Game.h", "Game::build(string)", "Using the built-in fallback enemy.", {MakeVar("assets", options.assets)});
    sprite = SpriteSheet();
    if(!Data.sprite.empty() && !LoadSprite(EnemyFolder(options.assets, Name) + "/" + Data.sprite, sprite))
      LogWarning("Game.h", "Game::build(string)", "The enemy is drawn as a plain shape.", {MakeVar("enemy", Name)});
    Scene = make_unique<World>(current, Data);
    Store = make_shared<ModelStore>(CellGrid(), Data.ai);
    profile = options.profile.empty() ? "saves/profile_" + Name + ".txt" : options.profile;
    saving = options.ai && profile != "none";
    if(saving){
      error_code Ignored;
      filesystem::create_directories(filesystem::path(profile).parent_path(), Ignored);
      if(filesystem::exists(profile))
        Store->load(profile);
    }
    if(options.ai){
      shared_ptr<PolicyNet> Net = make_shared<PolicyNet>();
      string NetPath = !options.network.empty() ? options.network : (Data.ai.network.empty() ? string() : options.assets + "/" + Data.ai.network);
      if(!NetPath.empty())
        Net->load(NetPath);
      Scene->enemy.enableBrain(Store, Net, 1);
    }
  }

  vector<MenuItem> menuItems(const GameWindow& Win, bool Debug) const{
    auto Toggle = [](bool On){
      return string(On ? "on" : "off");
    };
    auto LogItem = [&](const string& Label, int Type){
      MenuItem Item;
      Item.label = Label;
      Item.changes = true;
      Item.enabled = IsLogTypeCompiled(Type);
      Item.value = !IsLogTypeCompiled(Type) ? "removed at compile time" : Toggle(IsLogTypeEnabled(Type));
      return Item;
    };
    vector<MenuItem> Items(11);
    Items[0].label = "Resume";
    Items[1].label = "Resolution";
    Items[1].value = to_string(Resolutions()[resolution].first) + "x" + to_string(Resolutions()[resolution].second) + (Win.isFullscreen() ? " (window mode only)" : "");
    Items[1].changes = true;
    Items[2].label = "Full screen";
    Items[2].value = Toggle(Win.isFullscreen());
    Items[2].changes = true;
    Items[3].label = "Enemy type";
    Items[3].value = options.enemy;
    Items[3].changes = true;
    Items[4].label = "Level";
    Items[4].value = current.id.empty() ? current.name : current.id;
    Items[4].changes = true;
    Items[4].enabled = !levels.empty();
    Items[5].label = "Show debug info";
    Items[5].value = Toggle(Debug);
    Items[5].changes = true;
    Items[6] = LogItem("Log info", 0);
    Items[7] = LogItem("Log warnings", 1);
    Items[8] = LogItem("Log errors", 2);
    Items[9].label = "Restart fight";
    Items[10].label = "Quit";
    return Items;
  }

  void useMenuItem(int Index, int Move, GameWindow& Win, bool& Debug, bool& Quit){
    int Step = Move != 0 ? Move : 1;
    if(Index == 0)
      menuOpen = false;
    else if(Index == 1){
      int Count = static_cast<int>(Resolutions().size());
      resolution = (resolution + Step + Count) % Count;
      Win.resize(Resolutions()[resolution].first, Resolutions()[resolution].second);
    }
    else if(Index == 2)
      Win.setFullscreen(!Win.isFullscreen());
    else if(Index == 3){
      int Count = static_cast<int>(enemies.size());
      int Now = static_cast<int>(find(enemies.begin(), enemies.end(), options.enemy) - enemies.begin());
      build(enemies[(Now + Step + Count) % Count]);
    }
    else if(Index == 4){
      int Count = static_cast<int>(levels.size());
      int Now = static_cast<int>(find(levels.begin(), levels.end(), current.id) - levels.begin());
      enterLevel(levels[(Now + Step + Count) % Count], "start", string());
    }
    else if(Index == 5)
      Debug = !Debug;
    else if(Index >= 6 && Index <= 8)
      toggleLog(Index - 6);
    else if(Index == 9){
      Scene->reset();
      menuOpen = false;
    }
    else
      Quit = true;
  }
};
