// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <string>
#include <unordered_map>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "../lib/Debug.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>

// X11 defines some very common names as macros, they would break the Math library (`Complex`) and our own code if they stayed.
#undef Complex
#undef Convex
#undef Nonconvex
#undef Bool
#undef Status
#undef None
#undef Always
#undef Success
#undef True
#undef False

// --- Colors ---
/**
 * @brief A color made of red, green and blue from 0 to 255.
 */
struct Color{
  int r = 0;
  int g = 0;
  int b = 0;
};

/**
 * @brief Builds a color.
 *
 * @param R Red, 0 to 255.
 * @param G Green, 0 to 255.
 * @param B Blue, 0 to 255.
 * @return The color.
 */
inline Color Rgb(int R, int G, int B){
  Color Result;
  Result.r = R;
  Result.g = G;
  Result.b = B;
  return Result;
}

// --- Keys ---
/**
 * @brief The keys the test game cares about.
 */
enum class Key{
  Left,
  Right,
  Up,
  Down,
  A,
  D,
  W,
  S,
  Space,
  J,
  K,
  L,
  Z,
  X,
  C,
  R,
  Escape,
  F1,
  Shift,
  U,
  V,
  E,
  I,
  B,
  Q,
  Enter,
  F,
  F2,
  F3,
  F4,
  F11,
  Count
};

inline constexpr int KeyCount = static_cast<int>(Key::Count);

inline bool KeyFromSym(KeySym Sym, Key& Out){
  switch(Sym){
    case XK_Left: Out = Key::Left; return true;
    case XK_Right: Out = Key::Right; return true;
    case XK_Up: Out = Key::Up; return true;
    case XK_Down: Out = Key::Down; return true;
    case XK_a: case XK_A: Out = Key::A; return true;
    case XK_d: case XK_D: Out = Key::D; return true;
    case XK_w: case XK_W: Out = Key::W; return true;
    case XK_s: case XK_S: Out = Key::S; return true;
    case XK_space: Out = Key::Space; return true;
    case XK_j: case XK_J: Out = Key::J; return true;
    case XK_k: case XK_K: Out = Key::K; return true;
    case XK_l: case XK_L: Out = Key::L; return true;
    case XK_z: case XK_Z: Out = Key::Z; return true;
    case XK_x: case XK_X: Out = Key::X; return true;
    case XK_c: case XK_C: Out = Key::C; return true;
    case XK_r: case XK_R: Out = Key::R; return true;
    case XK_Escape: Out = Key::Escape; return true;
    case XK_F1: Out = Key::F1; return true;
    case XK_u: case XK_U: Out = Key::U; return true;
    case XK_v: case XK_V: Out = Key::V; return true;
    case XK_e: case XK_E: Out = Key::E; return true;
    case XK_i: case XK_I: Out = Key::I; return true;
    case XK_b: case XK_B: Out = Key::B; return true;
    case XK_q: case XK_Q: Out = Key::Q; return true;
    case XK_f: case XK_F: Out = Key::F; return true;
    case XK_F2: Out = Key::F2; return true;
    case XK_F3: Out = Key::F3; return true;
    case XK_F4: Out = Key::F4; return true;
    case XK_F11: Out = Key::F11; return true;
    case XK_Return: case XK_KP_Enter: Out = Key::Enter; return true;
    case XK_Shift_L: case XK_Shift_R: Out = Key::Shift; return true;
    default: return false;
  }
}

// --- Window ---
/**
 * @brief An X11 window with a back buffer, simple drawing and keyboard state. Everything is drawn into the back buffer and shown by `present`.
 * (It is called `GameWindow` because X11 already uses the name `Window` for its own type.)
 */
class GameWindow{
public:
  GameWindow(){
    for(int i = 0; i < KeyCount; i++){
      down[i] = false;
      pressedFlag[i] = false;
      releasedFlag[i] = false;
    }
  }
  ~GameWindow(){
    close();
  }
  GameWindow(const GameWindow&) = delete;
  GameWindow& operator=(const GameWindow&) = delete;

  // --- Lifetime ---
  /**
   * @brief Opens a window (it can be resized with `resize` and made full screen with `setFullscreen`).
   *
   * @param Width Width in pixels.
   * @param Height Height in pixels.
   * @param Title Title of the window.
   * @return `true` if the window was opened, `false` if there is no X server to talk to.
   */
  bool open(int Width, int Height, const string& Title){
    close();
    display = XOpenDisplay(nullptr);
    if(display == nullptr){
      LogError("Window.h", "GameWindow::open(int, int, string)", "Cannot open the X11 display, is DISPLAY set and an X server running?", {DEBUG_VAR(Width), DEBUG_VAR(Height)});
      return false;
    }
    screen = DefaultScreen(display);
    w = Width;
    h = Height;
    window = XCreateSimpleWindow(display, RootWindow(display, screen), 0, 0, Width, Height, 0, BlackPixel(display, screen), BlackPixel(display, screen));
    XStoreName(display, window, Title.c_str());
    XSelectInput(display, window, KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | ExposureMask | StructureNotifyMask | FocusChangeMask);
    closeAtom = XInternAtom(display, "WM_DELETE_WINDOW", 0);
    XSetWMProtocols(display, window, &closeAtom, 1);
    gc = XCreateGC(display, window, 0, nullptr);
    buffer = XCreatePixmap(display, window, Width, Height, DefaultDepth(display, screen));
    XkbSetDetectableAutoRepeat(display, 1, nullptr);
    XMapWindow(display, window);
    XFlush(display);
    closing = false;
    return true;
  }

  /**
   * @brief Closes the window. Safe to call more than once, the destructor calls it too.
   */
  void close(){
    if(display == nullptr)
      return;
    XFreePixmap(display, buffer);
    XFreeGC(display, gc);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    display = nullptr;
    pixels.clear();
  }

  // --- Queries ---
  /**
   * @brief Tells whether the window is open.
   *
   * @return `true` if `open` succeeded and the window was not closed.
   */
  bool isOpen() const{
    return display != nullptr;
  }

  /**
   * @brief Tells whether the user asked to close the window (the close button).
   *
   * @return `true` after the close button was pressed.
   */
  bool shouldClose() const{
    return closing;
  }

  /**
   * @brief Returns the width of the window.
   *
   * @return The width in pixels.
   */
  int width() const{
    return w;
  }

  /**
   * @brief Returns the height of the window.
   *
   * @return The height in pixels.
   */
  int height() const{
    return h;
  }

  // --- Events and keys ---
  /**
   * @brief Reads all waiting events and updates the key state. Call it once per frame, before reading keys.
   */
  void pollEvents(){
    if(display == nullptr)
      return;
    for(int i = 0; i < KeyCount; i++){
      pressedFlag[i] = false;
      releasedFlag[i] = false;
    }
    for(int i = 0; i < 3; i++){
      mousePressedFlag[i] = false;
      mouseReleasedFlag[i] = false;
    }
    while(XPending(display) > 0){
      XEvent Event;
      XNextEvent(display, &Event);
      if(Event.type == KeyPress || Event.type == KeyRelease){
        Key Which;
        if(!KeyFromSym(XLookupKeysym(&Event.xkey, 0), Which))
          continue;
        int Index = static_cast<int>(Which);
        bool Now = Event.type == KeyPress;
        if(Now && !down[Index])
          pressedFlag[Index] = true;
        if(!Now && down[Index])
          releasedFlag[Index] = true;
        down[Index] = Now;
      }
      else if(Event.type == ButtonPress || Event.type == ButtonRelease){
        int Index = static_cast<int>(Event.xbutton.button) - 1;
        mouseX = Event.xbutton.x;
        mouseY = Event.xbutton.y;
        if(Index >= 0 && Index < 3){
          bool Now = Event.type == ButtonPress;
          if(Now && !mouseDown[Index])
            mousePressedFlag[Index] = true;
          if(!Now && mouseDown[Index])
            mouseReleasedFlag[Index] = true;
          mouseDown[Index] = Now;
        }
      }
      else if(Event.type == MotionNotify){
        mouseX = Event.xmotion.x;
        mouseY = Event.xmotion.y;
      }
      else if(Event.type == ConfigureNotify){
        if(Event.xconfigure.width != w || Event.xconfigure.height != h)
          resizeBuffer(Event.xconfigure.width, Event.xconfigure.height);
      }
      else if(Event.type == ClientMessage && static_cast<Atom>(Event.xclient.data.l[0]) == closeAtom)
        closing = true;
      else if(Event.type == FocusOut)
      {
        for(int i = 0; i < KeyCount; i++){
          if(down[i])
            releasedFlag[i] = true;
          down[i] = false;
        }
        for(int i = 0; i < 3; i++){
          if(mouseDown[i])
            mouseReleasedFlag[i] = true;
          mouseDown[i] = false;
        }
      }
    }
  }

  /**
   * @brief Tells whether a key is down.
   *
   * @param Which Key to look at.
   * @return `true` while the key is held.
   */
  bool keyDown(Key Which) const{
    return down[static_cast<int>(Which)];
  }

  /**
   * @brief Tells whether a key went down since the last `pollEvents`.
   *
   * @param Which Key to look at.
   * @return `true` only for the frame the key went down.
   */
  bool keyPressed(Key Which) const{
    return pressedFlag[static_cast<int>(Which)];
  }

  /**
   * @brief Tells whether a key went up since the last `pollEvents`.
   *
   * @param Which Key to look at.
   * @return `true` only for the frame the key went up.
   */
  bool keyReleased(Key Which) const{
    return releasedFlag[static_cast<int>(Which)];
  }

  // --- Mouse ---
  /**
   * @brief Returns the x position of the mouse in window pixels.
   *
   * @return The x position.
   */
  int mouseXPos() const{
    return mouseX;
  }

  /**
   * @brief Returns the y position of the mouse in window pixels.
   *
   * @return The y position.
   */
  int mouseYPos() const{
    return mouseY;
  }

  /**
   * @brief Tells whether a mouse button is down.
   *
   * @param Button 0 left, 1 middle, 2 right.
   * @return `true` while the button is held.
   */
  bool mouseHeld(int Button) const{
    return Button >= 0 && Button < 3 && mouseDown[Button];
  }

  /**
   * @brief Tells whether a mouse button went down since the last `pollEvents`.
   *
   * @param Button 0 left, 1 middle, 2 right.
   * @return `true` only for the frame the button went down.
   */
  bool mousePressed(int Button) const{
    return Button >= 0 && Button < 3 && mousePressedFlag[Button];
  }

  /**
   * @brief Tells whether a mouse button went up since the last `pollEvents`.
   *
   * @param Button 0 left, 1 middle, 2 right.
   * @return `true` only for the frame the button went up.
   */
  bool mouseReleased(int Button) const{
    return Button >= 0 && Button < 3 && mouseReleasedFlag[Button];
  }

  // --- Window mode ---
  /**
   * @brief Changes the size of the window (ignored while it is full screen).
   *
   * @param Width New width in pixels.
   * @param Height New height in pixels.
   */
  void resize(int Width, int Height){
    if(display == nullptr || fullscreen)
      return;
    XResizeWindow(display, window, Width, Height);
    resizeBuffer(Width, Height);
    XFlush(display);
  }

  /**
   * @brief Switches full screen on or off through the window manager.
   *
   * @param Enabled `true` for full screen.
   */
  void setFullscreen(bool Enabled){
    if(display == nullptr || fullscreen == Enabled)
      return;
    fullscreen = Enabled;
    Atom State = XInternAtom(display, "_NET_WM_STATE", 0);
    Atom Full = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", 0);
    XEvent Event = {};
    Event.xclient.type = ClientMessage;
    Event.xclient.window = window;
    Event.xclient.message_type = State;
    Event.xclient.format = 32;
    Event.xclient.data.l[0] = Enabled ? 1 : 0;
    Event.xclient.data.l[1] = static_cast<long>(Full);
    Event.xclient.data.l[2] = 0;
    Event.xclient.data.l[3] = 1;
    XSendEvent(display, RootWindow(display, screen), 0, SubstructureRedirectMask | SubstructureNotifyMask, &Event);
    XFlush(display);
  }

  /**
   * @brief Tells whether full screen was asked for.
   *
   * @return `true` if the window is (being made) full screen.
   */
  bool isFullscreen() const{
    return fullscreen;
  }

  /**
   * @brief Sets the view used by every drawing call until `resetView`: a point `(X, Y)` of the drawn coordinates becomes `((X - OffsetX) * Scale, (Y - OffsetY) * Scale)`
   * on the screen, sizes and line widths are multiplied by `Scale`. Text keeps its size. Used for the camera.
   *
   * @param OffsetX Drawn x that appears at the left edge.
   * @param OffsetY Drawn y that appears at the top edge.
   * @param Scale Zoom factor.
   */
  void setView(double OffsetX, double OffsetY, double Scale){
    viewX = OffsetX;
    viewY = OffsetY;
    viewScale = Scale;
  }

  /**
   * @brief Goes back to drawing in window pixels.
   */
  void resetView(){
    viewX = 0;
    viewY = 0;
    viewScale = 1;
  }

  // --- Drawing ---
  /**
   * @brief Fills the whole back buffer with a color.
   *
   * @param Fill Color to fill with.
   */
  void clear(Color Fill){
    if(display == nullptr)
      return;
    XSetForeground(display, gc, pixelFor(Fill));
    XFillRectangle(display, buffer, gc, 0, 0, w, h);
  }

  /**
   * @brief Draws a filled rectangle.
   *
   * @param X Left edge.
   * @param Y Top edge.
   * @param Width Width in pixels.
   * @param Height Height in pixels.
   * @param Fill Color of the rectangle.
   */
  void fillRect(int X, int Y, int Width, int Height, Color Fill){
    if(display == nullptr || Width <= 0 || Height <= 0)
      return;
    XSetForeground(display, gc, pixelFor(Fill));
    int Right = vx(X + Width), Bottom = vy(Y + Height);
    XFillRectangle(display, buffer, gc, vx(X), vy(Y), static_cast<unsigned>(max(1, Right - vx(X))), static_cast<unsigned>(max(1, Bottom - vy(Y))));
  }

  /**
   * @brief Draws the outline of a rectangle.
   *
   * @param X Left edge.
   * @param Y Top edge.
   * @param Width Width in pixels.
   * @param Height Height in pixels.
   * @param Line Color of the outline.
   */
  void drawRect(int X, int Y, int Width, int Height, Color Line){
    if(display == nullptr || Width <= 0 || Height <= 0)
      return;
    XSetForeground(display, gc, pixelFor(Line));
    XSetLineAttributes(display, gc, 1, LineSolid, CapButt, JoinMiter);
    XDrawRectangle(display, buffer, gc, vx(X), vy(Y), static_cast<unsigned>(max(1, vx(X + Width) - vx(X) - 1)), static_cast<unsigned>(max(1, vy(Y + Height) - vy(Y) - 1)));
  }

  /**
   * @brief Draws a line.
   *
   * @param X1 Start x.
   * @param Y1 Start y.
   * @param X2 End x.
   * @param Y2 End y.
   * @param Line Color of the line.
   * @param Thickness Thickness in pixels.
   */
  void drawLine(int X1, int Y1, int X2, int Y2, Color Line, int Thickness = 1){
    if(display == nullptr)
      return;
    XSetForeground(display, gc, pixelFor(Line));
    XSetLineAttributes(display, gc, max(1, static_cast<int>(Thickness * viewScale)), LineSolid, CapButt, JoinMiter);
    XDrawLine(display, buffer, gc, vx(X1), vy(Y1), vx(X2), vy(Y2));
  }

  /**
   * @brief Draws a filled convex polygon.
   *
   * @param Corners Corner points in pixels, in order.
   * @param Fill Color of the polygon.
   */
  void fillPolygon(const vector<pair<int, int>>& Corners, Color Fill){
    if(display == nullptr || Corners.size() < 3)
      return;
    vector<XPoint> Points;
    for(const pair<int, int>& C : Corners)
      Points.push_back(XPoint{static_cast<short>(vx(C.first)), static_cast<short>(vy(C.second))});
    XSetForeground(display, gc, pixelFor(Fill));
    XFillPolygon(display, buffer, gc, Points.data(), static_cast<int>(Points.size()), 2 /* X11 Convex */, CoordModeOrigin);
  }

  /**
   * @brief Draws the outline of a polygon.
   *
   * @param Corners Corner points in pixels, in order. The last one is joined to the first.
   * @param Line Color of the outline.
   */
  void drawPolygon(const vector<pair<int, int>>& Corners, Color Line){
    if(display == nullptr || Corners.size() < 2)
      return;
    vector<XPoint> Points;
    for(const pair<int, int>& C : Corners)
      Points.push_back(XPoint{static_cast<short>(vx(C.first)), static_cast<short>(vy(C.second))});
    Points.push_back(Points[0]);
    XSetForeground(display, gc, pixelFor(Line));
    XSetLineAttributes(display, gc, 1, LineSolid, CapButt, JoinMiter);
    XDrawLines(display, buffer, gc, Points.data(), static_cast<int>(Points.size()), CoordModeOrigin);
  }

  /**
   * @brief Draws a filled circle.
   *
   * @param X Center x.
   * @param Y Center y.
   * @param Radius Radius in pixels.
   * @param Fill Color of the circle.
   */
  void fillCircle(int X, int Y, int Radius, Color Fill){
    if(display == nullptr || Radius <= 0)
      return;
    XSetForeground(display, gc, pixelFor(Fill));
    int R = max(1, static_cast<int>(Radius * viewScale));
    XFillArc(display, buffer, gc, vx(X) - R, vy(Y) - R, R * 2, R * 2, 0, 360 * 64);
  }

  /**
   * @brief Draws the outline of a circle.
   *
   * @param X Center x.
   * @param Y Center y.
   * @param Radius Radius in pixels.
   * @param Ink Color of the line.
   */
  void drawCircle(int X, int Y, int Radius, Color Ink){
    if(display == nullptr || Radius <= 0)
      return;
    XSetForeground(display, gc, pixelFor(Ink));
    XSetLineAttributes(display, gc, 2, LineSolid, CapButt, JoinMiter);
    int R = max(1, static_cast<int>(Radius * viewScale));
    XDrawArc(display, buffer, gc, vx(X) - R, vy(Y) - R, R * 2, R * 2, 0, 360 * 64);
    XSetLineAttributes(display, gc, 1, LineSolid, CapButt, JoinMiter);
  }

  /**
   * @brief Draws text with the default X11 font.
   *
   * @param X Left edge of the text.
   * @param Y Baseline of the text.
   * @param Text Text to draw.
   * @param Ink Color of the text.
   */
  void drawText(int X, int Y, const string& Text, Color Ink){
    if(display == nullptr || Text.empty())
      return;
    XSetForeground(display, gc, pixelFor(Ink));
    XDrawString(display, buffer, gc, vx(X), vy(Y), Text.c_str(), static_cast<int>(Text.size()));
  }

  /**
   * @brief Shows the back buffer in the window.
   */
  void present(){
    if(display == nullptr)
      return;
    XCopyArea(display, buffer, window, gc, 0, 0, w, h, 0, 0);
    XFlush(display);
  }

  /**
   * @brief Saves the current back buffer as a PPM image, handy for checking what was drawn.
   *
   * @param Path File to write.
   * @return `true` if the file was written.
   */
  bool savePpm(const string& Path) const{
    if(display == nullptr)
      return false;
    XImage* Image = XGetImage(display, buffer, 0, 0, w, h, AllPlanes, ZPixmap);
    if(Image == nullptr){
      LogError("Window.h", "GameWindow::savePpm(string)", "Cannot read the back buffer.", {DEBUG_VAR(Path)});
      return false;
    }
    FILE* File = fopen(Path.c_str(), "wb");
    if(File == nullptr){
      LogError("Window.h", "GameWindow::savePpm(string)", "Cannot open the file for writing.", {DEBUG_VAR(Path)});
      XDestroyImage(Image);
      return false;
    }
    Visual* Screen = DefaultVisual(display, screen);
    fprintf(File, "P6\n%d %d\n255\n", w, h);
    for(int y = 0; y < h; y++)
      for(int x = 0; x < w; x++){
        unsigned long Pixel = XGetPixel(Image, x, y);
        unsigned char Rgb3[3] = {channel(Pixel, Screen->red_mask), channel(Pixel, Screen->green_mask), channel(Pixel, Screen->blue_mask)};
        fwrite(Rgb3, 1, 3, File);
      }
    fclose(File);
    XDestroyImage(Image);
    return true;
  }

private:
  bool mouseDown[3] = {false, false, false};
  bool mousePressedFlag[3] = {false, false, false};
  bool mouseReleasedFlag[3] = {false, false, false};
  int mouseX = 0;
  int mouseY = 0;
  bool fullscreen = false;
  double viewX = 0;
  double viewY = 0;
  double viewScale = 1;

  int vx(int X) const{
    return static_cast<int>(floor((X - viewX) * viewScale + 0.5));
  }

  int vy(int Y) const{
    return static_cast<int>(floor((Y - viewY) * viewScale + 0.5));
  }

  void resizeBuffer(int Width, int Height){
    if(Width < 1 || Height < 1)
      return;
    w = Width;
    h = Height;
    XFreePixmap(display, buffer);
    buffer = XCreatePixmap(display, window, Width, Height, DefaultDepth(display, screen));
  }

  Display* display = nullptr;
  Window window = 0;
  Pixmap buffer = 0;
  GC gc = nullptr;
  int screen = 0;
  Atom closeAtom = 0;
  bool closing = false;
  int w = 0;
  int h = 0;
  bool down[KeyCount];
  bool pressedFlag[KeyCount];
  bool releasedFlag[KeyCount];
  unordered_map<uint32_t, unsigned long> pixels;

  static unsigned char channel(unsigned long Pixel, unsigned long Mask){
    if(Mask == 0)
      return 0;
    int Shift = __builtin_ctzl(Mask);
    int Bits = __builtin_popcountl(Mask);
    unsigned long Value = (Pixel & Mask) >> Shift;
    if(Bits < 8)
      return static_cast<unsigned char>(Value * 255 / ((1UL << Bits) - 1));
    return static_cast<unsigned char>(Value >> (Bits - 8));
  }

  unsigned long pixelFor(Color Wanted){
    uint32_t Code = (static_cast<uint32_t>(Wanted.r & 255) << 16) | (static_cast<uint32_t>(Wanted.g & 255) << 8) | static_cast<uint32_t>(Wanted.b & 255);
    auto Found = pixels.find(Code);
    if(Found != pixels.end())
      return Found->second;
    XColor Ask;
    Ask.red = static_cast<unsigned short>((Wanted.r & 255) * 257);
    Ask.green = static_cast<unsigned short>((Wanted.g & 255) * 257);
    Ask.blue = static_cast<unsigned short>((Wanted.b & 255) * 257);
    Ask.flags = DoRed | DoGreen | DoBlue;
    XAllocColor(display, DefaultColormap(display, screen), &Ask);
    pixels[Code] = Ask.pixel;
    return Ask.pixel;
  }
};
