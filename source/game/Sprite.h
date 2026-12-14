#pragma once
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "../lib/Math/Math.h"

// --- Sprite data ---
/**
 * @brief One color of a sprite palette.
 */
struct SpriteColor{
  int r = 255;
  int g = 255;
  int b = 255;
};

/**
 * @brief One picture of a sprite: a grid of palette indexes, `-1` is transparent. Row 0 is the top row.
 */
struct SpriteFrame{
  string name;
  int width = 0;
  int height = 0;
  vector<int> pixels;

  /**
   * @brief Returns the palette index of a pixel.
   *
   * @param X Column.
   * @param Y Row.
   * @return The palette index, `-1` for a transparent pixel or a pixel outside of the frame.
   */
  int at(int X, int Y) const{
    if(X < 0 || Y < 0 || X >= width || Y >= height)
      return -1;
    return pixels[static_cast<size_t>(Y) * width + X];
  }
};

/**
 * @brief A named sequence of frames. `fps` is how many frames are shown per second, `loop` tells whether it starts over after the last frame.
 */
struct SpriteAnimation{
  string name;
  vector<int> frames;
  Double fps = 6;
  bool loop = true;
};

// --- Sprite sheet ---
/**
 * @brief The pictures and animations of one character, loaded from a text file (`LoadSprite`). Everything is drawn from palette indexes, so no image library is needed.
 * `scale` is the world size of one pixel and `anchor` is the pixel that sits on the character's feet (the middle of the feet, on the ground).
 * Sprites face to the right, the game mirrors them for a character that faces left.
 *
 * The file format:
 * @code
 * [sprite]
 * scale = 3           (world units per pixel)
 * anchor = 16 30      (pixel that is placed on the feet)
 * [palette]
 * b = 190 70 60       (one letter, then red green blue; '.' is always transparent)
 * [frame idle0]
 * row = ..bbbb..      (every row has the same number of letters)
 * [animation idle]
 * frames = idle0 idle1
 * fps = 2
 * loop = true
 * @endcode
 */
struct SpriteSheet{
  // --- Data ---
  Double scale = 3;
  Double anchorX = 0;
  Double anchorY = 0;
  vector<SpriteColor> palette;
  vector<SpriteFrame> frames;
  vector<SpriteAnimation> animations;

  // --- Queries ---
  /**
   * @brief Tells whether the sheet has no frames, so there is nothing to draw.
   *
   * @return `true` if there are no frames.
   */
  bool empty() const{
    return frames.empty();
  }

  /**
   * @brief Finds an animation by name.
   *
   * @param Name Name of the animation, for example `"walk"`.
   * @return The animation, or `nullptr` if there is none with that name.
   */
  const SpriteAnimation* animation(const string& Name) const{
    for(const SpriteAnimation& A : animations)
      if(A.name == Name)
        return &A;
    return nullptr;
  }

  /**
   * @brief Returns the frame that an animation shows after some time. A looping animation starts over, a one shot animation stays on its last frame.
   * A missing animation falls back to `idle`, then to the first frame.
   *
   * @param Name Name of the animation.
   * @param Time Seconds since the animation started.
   * @return The index of the frame in `frames`, `-1` if the sheet is empty.
   */
  int frameAt(const string& Name, Double Time) const{
    if(frames.empty())
      return -1;
    const SpriteAnimation* A = animation(Name);
    if(A == nullptr)
      A = animation("idle");
    if(A == nullptr || A->frames.empty())
      return 0;
    long Step = static_cast<long>(floor((Max(Time, Double(0)) * A->fps).raw()));
    long Count = static_cast<long>(A->frames.size());
    return A->frames[static_cast<size_t>(A->loop ? Step % Count : (Step < Count ? Step : Count - 1))];
  }

  /**
   * @brief Returns the frame that an animation shows at a progress from 0 to 1, spreading all its frames over the progress. Used for attacks whose length is set by the game.
   *
   * @param Name Name of the animation.
   * @param Progress How far the action is, from 0 (start) to 1 (end).
   * @return The index of the frame in `frames`, `-1` if the sheet is empty.
   */
  int frameAtProgress(const string& Name, Double Progress) const{
    if(frames.empty())
      return -1;
    const SpriteAnimation* A = animation(Name);
    if(A == nullptr)
      A = animation("idle");
    if(A == nullptr || A->frames.empty())
      return 0;
    long Count = static_cast<long>(A->frames.size());
    long Step = static_cast<long>(floor((Clamp(Progress, Double(0), Double(0.9999)) * Double(Count)).raw()));
    return A->frames[static_cast<size_t>(Step)];
  }
};

// --- Loading ---
/**
 * @brief Loads a sprite sheet from a text file (the format is described at `SpriteSheet`). Lines starting with `#` are comments.
 * Bad lines are reported as warnings and skipped, a frame whose rows have different lengths or use an unknown letter is dropped.
 *
 * @param Path Path of the sprite file.
 * @param Out Receives the sheet. Left unchanged when the file cannot be opened or has no frames.
 * @return `true` if the file was read and has at least one frame.
 */
inline bool LoadSprite(const string& Path, SpriteSheet& Out){
  ifstream File(Path);
  if(!File){
    LogError("Sprite.h", "LoadSprite(string, SpriteSheet)", "Cannot open the sprite file.", {MakeVar("path", Path)});
    return false;
  }
  SpriteSheet Sheet;
  map<char, int> Letters;
  vector<string> Rows;
  string FrameName;
  int Section = 0;
  string Line;
  int LineNumber = 0;
  auto Trim = [](const string& Text){
    size_t A = Text.find_first_not_of(" \t\r\n");
    if(A == string::npos)
      return string();
    return Text.substr(A, Text.find_last_not_of(" \t\r\n") - A + 1);
  };
  auto Flush = [&](){
    if(FrameName.empty())
      return;
    SpriteFrame Frame;
    Frame.name = FrameName;
    Frame.height = static_cast<int>(Rows.size());
    Frame.width = Rows.empty() ? 0 : static_cast<int>(Rows[0].size());
    bool Good = Frame.width > 0;
    for(const string& Row : Rows){
      if(static_cast<int>(Row.size()) != Frame.width)
        Good = false;
      for(char Letter : Row){
        if(Letter == '.' || Letter == ' '){
          Frame.pixels.push_back(-1);
          continue;
        }
        map<char, int>::iterator It = Letters.find(Letter);
        if(It == Letters.end()){
          Good = false;
          break;
        }
        Frame.pixels.push_back(It->second);
      }
    }
    if(Good)
      Sheet.frames.push_back(Frame);
    else
      LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "A frame has rows of different lengths or an unknown letter, it is dropped.", {MakeVar("path", Path), MakeVar("frame", FrameName)});
    FrameName.clear();
    Rows.clear();
  };
  while(getline(File, Line)){
    LineNumber++;
    Line = Trim(Line);
    if(Line.empty() || Line[0] == '#')
      continue;
    if(Line[0] == '['){
      Flush();
      size_t Close = Line.find(']');
      string Header = Trim(Line.substr(1, Close == string::npos ? string::npos : Close - 1));
      if(Header == "sprite")
        Section = 1;
      else if(Header == "palette")
        Section = 2;
      else if(Header.rfind("frame", 0) == 0){
        Section = 3;
        FrameName = Trim(Header.substr(5));
      }
      else if(Header.rfind("animation", 0) == 0){
        Section = 4;
        SpriteAnimation A;
        A.name = Trim(Header.substr(9));
        Sheet.animations.push_back(A);
      }
      else{
        Section = 0;
        LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "Unknown section, its lines are skipped.", {MakeVar("header", Header), MakeVar("line", LineNumber)});
      }
      continue;
    }
    size_t Equals = Line.find('=');
    if(Equals == string::npos || Section == 0){
      LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "Line skipped.", {MakeVar("line", LineNumber)});
      continue;
    }
    string Key = Trim(Line.substr(0, Equals));
    string Text = Trim(Line.substr(Equals + 1));
    istringstream Words(Text);
    if(Section == 1){
      double A = 0, B = 0;
      Words >> A >> B;
      if(Key == "scale")
        Sheet.scale = A;
      else if(Key == "anchor"){
        Sheet.anchorX = A;
        Sheet.anchorY = B;
      }
      else
        LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "Unknown key, skipped.", {MakeVar("key", Key), MakeVar("line", LineNumber)});
    }
    else if(Section == 2){
      SpriteColor Color;
      if(Key.size() != 1 || !(Words >> Color.r >> Color.g >> Color.b))
        LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "A palette line is a letter and three numbers.", {MakeVar("line", LineNumber)});
      else{
        Letters[Key[0]] = static_cast<int>(Sheet.palette.size());
        Sheet.palette.push_back(Color);
      }
    }
    else if(Section == 3){
      if(Key == "row")
        Rows.push_back(Text);
      else
        LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "A frame only has 'row' lines.", {MakeVar("line", LineNumber)});
    }
    else if(Section == 4){
      SpriteAnimation& A = Sheet.animations.back();
      if(Key == "frames"){
        string Word;
        while(Words >> Word){
          int Found = -1;
          for(size_t i = 0; i < Sheet.frames.size(); i++)
            if(Sheet.frames[i].name == Word)
              Found = static_cast<int>(i);
          if(Found < 0)
            LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "An animation uses a frame that is not defined above it.", {MakeVar("frame", Word), MakeVar("line", LineNumber)});
          else
            A.frames.push_back(Found);
        }
      }
      else if(Key == "fps"){
        double Value = 6;
        Words >> Value;
        A.fps = Value > 0 ? Value : 6;
      }
      else if(Key == "loop")
        A.loop = Text == "true" || Text == "1" || Text == "yes";
      else
        LogWarning("Sprite.h", "LoadSprite(string, SpriteSheet)", "Unknown key, skipped.", {MakeVar("key", Key), MakeVar("line", LineNumber)});
    }
  }
  Flush();
  if(Sheet.frames.empty()){
    LogError("Sprite.h", "LoadSprite(string, SpriteSheet)", "The sprite file has no frames.", {MakeVar("path", Path)});
    return false;
  }
  Out = Sheet;
  LogInfo("Sprite.h", "LoadSprite(string, SpriteSheet)", "Sprite loaded.", {MakeVar("frames", Sheet.frames.size()), MakeVar("animations", Sheet.animations.size())});
  return true;
}
