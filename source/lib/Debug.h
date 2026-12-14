#pragma once
#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <chrono>
#include <ctime>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <typeinfo>
#if defined(__has_include)
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define DEBUG_HAS_CXXABI
#endif
#endif
#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

using namespace std;

// --- Log types ---
/**
 * @brief Severity of a log entry. A higher number is more severe and gets a stronger color
 * (info is cyan, warning is yellow, error is red, critical is bold white on red).
 */
enum LogType : int{
  LogTypeInfo = 0,
  LogTypeWarning = 1,
  LogTypeError = 2,
  LogTypeCritical = 3
};

inline constexpr int LogTypeCount = 4;

// --- Fields ---
inline constexpr int LogFieldCount = 9;

/**
 * @brief Bitmask of the fields shown in a log entry, written as a string of `0` and `1` (a `1` shows the field).
 * The tag (`[ERROR]`) and the message are always shown, everything else is chosen with the 9 characters, read from left to right:
 *
 *     position  field      shows
 *     1         Time       clock time `09:57:38.532`
 *     2         Elapsed    seconds since the program started `+0.123s`
 *     3         Thread     number of the calling thread `[T1]`
 *     4         Library    library or file name `Combinatorics.h`
 *     5         Function   function name `Factorial(T)`
 *     6         Place      file and line of the `DebugLog` call `(main.cpp:42)`
 *     7         Types      type of every attached variable `double`
 *     8         Names      name of every attached variable `Speed`
 *     9         Values     value of every attached variable `3.5`
 *
 * For example `"000110000"` shows library and function, `"100111011"` adds time, place, names and values, `"111111111"` shows everything.
 * A shorter string is filled with zeros on the right. The characters ` `, `_`, `|` and `,` are ignored, so `"1001 1000 0"` is allowed for readability.
 * Fields can also be combined with `|` from the constants `LogFieldTime`, `LogFieldElapsed`, ... (`LogFieldLibrary | LogFieldFunction`).
 * `LogFieldsDefault` means "the default fields of the entry's type", and can be combined too (`LogFieldsDefault | LogFieldTime` adds the time to the default).
 */
struct LogFields{
  uint32_t bits;
  // --- Constructors ---
  constexpr LogFields() : bits(0) {}
  /**
   * @brief Constructs the fields from a string of `0` and `1`, see the description of `LogFields`.
   *
   * @param Text String of `0` and `1`, one character per field, left to right.
   */
  constexpr LogFields(const char* Text) : bits(parse(Text)) {}
  static constexpr LogFields fromBits(uint32_t Bits){
    LogFields Result;
    Result.bits = Bits;
    return Result;
  }
  // --- Parsing ---
  static constexpr uint32_t parse(const char* Text){
    uint32_t Result = 0;
    int Position = 0;
    if(Text == nullptr)
      return 0;
    for(int i = 0; Text[i] != '\0'; i++){
      if(Text[i] != '0' && Text[i] != '1')
        continue;
      if(Position < LogFieldCount && Text[i] == '1')
        Result |= (uint32_t(1) << Position);
      Position++;
    }
    return Result;
  }
  // --- Operators ---
  /**
   * @brief Computes the union of two sets of fields.
   *
   * @param Other The other set.
   * @return The union.
   */
  constexpr LogFields operator| (const LogFields& Other) const{ return fromBits(bits | Other.bits); }
  /**
   * @brief Computes the intersection of two sets of fields.
   *
   * @param Other The other set.
   * @return The intersection.
   */
  constexpr LogFields operator& (const LogFields& Other) const{ return fromBits(bits & Other.bits); }
  /**
   * @brief Computes the fields that are not in this set (the 9 real fields only).
   *
   * @return The complement.
   */
  constexpr LogFields operator~ () const{ return fromBits(~bits & ((uint32_t(1) << LogFieldCount) - 1)); }
  constexpr bool operator== (const LogFields& Other) const{ return bits == Other.bits; }
  constexpr bool operator!= (const LogFields& Other) const{ return bits != Other.bits; }
  /**
   * @brief Tests whether all the fields of another set are in this one.
   *
   * @param Other The fields to look for.
   * @return `true` if every field of `Other` is set here.
   */
  constexpr bool has(const LogFields& Other) const{ return (bits & Other.bits) == Other.bits; }
  // --- Text form ---
  /**
   * @brief Returns the string form, 9 characters of `0` and `1`, for example `000110000`.
   *
   * @return The string form.
   */
  string toString() const{
    string Result;
    for(int i = 0; i < LogFieldCount; i++)
      Result += (bits >> i) & 1 ? '1' : '0';
    return Result;
  }
};

inline constexpr uint32_t LogFieldMask = (uint32_t(1) << LogFieldCount) - 1;

inline constexpr LogFields LogFieldTime = LogFields::fromBits(uint32_t(1) << 0);
inline constexpr LogFields LogFieldElapsed = LogFields::fromBits(uint32_t(1) << 1);
inline constexpr LogFields LogFieldThread = LogFields::fromBits(uint32_t(1) << 2);
inline constexpr LogFields LogFieldLibrary = LogFields::fromBits(uint32_t(1) << 3);
inline constexpr LogFields LogFieldFunction = LogFields::fromBits(uint32_t(1) << 4);
inline constexpr LogFields LogFieldPlace = LogFields::fromBits(uint32_t(1) << 5);
inline constexpr LogFields LogFieldTypes = LogFields::fromBits(uint32_t(1) << 6);
inline constexpr LogFields LogFieldNames = LogFields::fromBits(uint32_t(1) << 7);
inline constexpr LogFields LogFieldValues = LogFields::fromBits(uint32_t(1) << 8);

/**
 * @brief No optional field, only the tag and the message (`"000000000"`).
 */
inline constexpr LogFields LogFieldsNone = LogFields::fromBits(0);

/**
 * @brief Every field (`"111111111"`).
 */
inline constexpr LogFields LogFieldsAll = LogFields::fromBits(LogFieldMask);

/**
 * @brief Use the default fields of the entry's type (see `SetLogDefaultFields`). Can be combined with `|` to add fields to the default.
 */
inline constexpr LogFields LogFieldsDefault = LogFields::fromBits(uint32_t(1) << 31);

// --- Compile flags ---
/**
 * Logging can be switched without changing any code, with compiler flags (for example `-DNODEBUGINFO`):
 * - `NODEBUGINFO` makes every `DebugLog` call do nothing: nothing is printed or counted (the arguments are still evaluated, so keep them cheap).
 * - `NODEBUG_INFO`, `NODEBUG_WARNING`, `NODEBUG_ERROR`, `NODEBUG_CRITICAL` make the calls of one type do nothing.
 * - `DEBUG_NO_TIME`, `DEBUG_NO_ELAPSED`, `DEBUG_NO_THREAD`, `DEBUG_NO_LIBRARY`, `DEBUG_NO_FUNCTION`, `DEBUG_NO_PLACE`,
 *   `DEBUG_NO_TYPES`, `DEBUG_NO_NAMES`, `DEBUG_NO_VALUES` remove one field from every entry.
 * - `DEBUG_ALLOW_FIELDS="\"101111111\""` allows only the fields marked with `1`, `DEBUG_FORCE_FIELDS="\"000000001\""` always shows the marked fields
 *   (both take the string form, so the quotes must reach the compiler: `-DDEBUG_ALLOW_FIELDS='"101111111"'`).
 * - `DEBUG_NO_COLOR` starts with colors off, `DEBUG_ABORT_ON_CRITICAL` starts with abort on critical entries on.
 * `SetLogMinType`, `SetLogFields` and the other settings still change the behaviour at runtime on top of these flags.
 */
#ifndef DEBUG_ALLOW_FIELDS
#define DEBUG_ALLOW_FIELDS "111111111"
#endif
#ifndef DEBUG_FORCE_FIELDS
#define DEBUG_FORCE_FIELDS "000000000"
#endif

#ifdef DEBUG_NO_TIME
#define DEBUG_REMOVED_TIME (uint32_t(1) << 0)
#else
#define DEBUG_REMOVED_TIME uint32_t(0)
#endif
#ifdef DEBUG_NO_ELAPSED
#define DEBUG_REMOVED_ELAPSED (uint32_t(1) << 1)
#else
#define DEBUG_REMOVED_ELAPSED uint32_t(0)
#endif
#ifdef DEBUG_NO_THREAD
#define DEBUG_REMOVED_THREAD (uint32_t(1) << 2)
#else
#define DEBUG_REMOVED_THREAD uint32_t(0)
#endif
#ifdef DEBUG_NO_LIBRARY
#define DEBUG_REMOVED_LIBRARY (uint32_t(1) << 3)
#else
#define DEBUG_REMOVED_LIBRARY uint32_t(0)
#endif
#ifdef DEBUG_NO_FUNCTION
#define DEBUG_REMOVED_FUNCTION (uint32_t(1) << 4)
#else
#define DEBUG_REMOVED_FUNCTION uint32_t(0)
#endif
#ifdef DEBUG_NO_PLACE
#define DEBUG_REMOVED_PLACE (uint32_t(1) << 5)
#else
#define DEBUG_REMOVED_PLACE uint32_t(0)
#endif
#ifdef DEBUG_NO_TYPES
#define DEBUG_REMOVED_TYPES (uint32_t(1) << 6)
#else
#define DEBUG_REMOVED_TYPES uint32_t(0)
#endif
#ifdef DEBUG_NO_NAMES
#define DEBUG_REMOVED_NAMES (uint32_t(1) << 7)
#else
#define DEBUG_REMOVED_NAMES uint32_t(0)
#endif
#ifdef DEBUG_NO_VALUES
#define DEBUG_REMOVED_VALUES (uint32_t(1) << 8)
#else
#define DEBUG_REMOVED_VALUES uint32_t(0)
#endif

inline constexpr uint32_t DebugCompileRemoved = DEBUG_REMOVED_TIME | DEBUG_REMOVED_ELAPSED | DEBUG_REMOVED_THREAD | DEBUG_REMOVED_LIBRARY | DEBUG_REMOVED_FUNCTION | DEBUG_REMOVED_PLACE | DEBUG_REMOVED_TYPES | DEBUG_REMOVED_NAMES | DEBUG_REMOVED_VALUES;
inline constexpr uint32_t DebugCompileAllow = LogFields::parse(DEBUG_ALLOW_FIELDS) & ~DebugCompileRemoved & LogFieldMask;
inline constexpr uint32_t DebugCompileForce = LogFields::parse(DEBUG_FORCE_FIELDS) & DebugCompileAllow;

#ifdef NODEBUGINFO
inline constexpr bool DebugInfoOn = false;
inline constexpr bool DebugWarningOn = false;
inline constexpr bool DebugErrorOn = false;
inline constexpr bool DebugCriticalOn = false;
#else
#ifdef NODEBUG_INFO
inline constexpr bool DebugInfoOn = false;
#else
inline constexpr bool DebugInfoOn = true;
#endif
#ifdef NODEBUG_WARNING
inline constexpr bool DebugWarningOn = false;
#else
inline constexpr bool DebugWarningOn = true;
#endif
#ifdef NODEBUG_ERROR
inline constexpr bool DebugErrorOn = false;
#else
inline constexpr bool DebugErrorOn = true;
#endif
#ifdef NODEBUG_CRITICAL
inline constexpr bool DebugCriticalOn = false;
#else
inline constexpr bool DebugCriticalOn = true;
#endif
#endif

#ifdef DEBUG_NO_COLOR
inline constexpr int DebugStartColorMode = 0;
#else
inline constexpr int DebugStartColorMode = 2;
#endif

#ifdef DEBUG_ABORT_ON_CRITICAL
inline constexpr bool DebugStartAbort = true;
#else
inline constexpr bool DebugStartAbort = false;
#endif

inline constexpr bool DebugTypeCompiled(int Type){
  return Type == LogTypeInfo ? DebugInfoOn : (Type == LogTypeWarning ? DebugWarningOn : (Type == LogTypeError ? DebugErrorOn : DebugCriticalOn));
}

// --- Call place ---
#if defined(__has_builtin)
#if __has_builtin(__builtin_FILE) && __has_builtin(__builtin_LINE)
#define DEBUG_CALL_FILE __builtin_FILE()
#define DEBUG_CALL_LINE __builtin_LINE()
#endif
#endif
#ifndef DEBUG_CALL_FILE
#define DEBUG_CALL_FILE ""
#define DEBUG_CALL_LINE 0
#endif

// --- Variable dumping ---
struct DebugVar{
  string name;
  string value;
  const type_info* type = nullptr;
};

inline void DebugReplaceAll(string& Text, const string& From, const string& To){
  size_t Pos = 0;
  while((Pos = Text.find(From, Pos)) != string::npos){
    Text.replace(Pos, From.size(), To);
    Pos += To.size();
  }
}

template<typename T>
string DebugString(const T& Value);

template<typename T>
string DebugString(const vector<T>& Values);

template<typename A, typename B>
string DebugString(const pair<A, B>& Value);

template<typename T>
string DebugString(const T& Value){
  ostringstream Out;
  Out << boolalpha << setprecision(10) << Value;
  return Out.str();
}

template<typename T>
string DebugString(const vector<T>& Values){
  string Result = "[";
  for(size_t i = 0; i < Values.size(); i++){
    if(i > 0)
      Result += ", ";
    Result += DebugString(Values[i]);
  }
  return Result + "]";
}

template<typename A, typename B>
string DebugString(const pair<A, B>& Value){
  return "(" + DebugString(Value.first) + ", " + DebugString(Value.second) + ")";
}

/**
 * @brief Builds a named value for a log entry, for example `MakeVar("N", N)`. The type of the value is remembered too.
 *
 * @param Name Name shown in the log.
 * @param Value Value shown in the log. Accepted types: anything `DebugString` accepts.
 * @return The named value.
 */
template<typename T>
DebugVar MakeVar(string Name, const T& Value){
  DebugVar Result;
  Result.name = Name;
  Result.value = DebugString(Value);
  while(!Result.value.empty() && (Result.value.back() == '\n' || Result.value.back() == ' '))
    Result.value.pop_back();
  DebugReplaceAll(Result.value, "\n", "; ");
  Result.type = &typeid(T);
  return Result;
}

/**
 * @brief Builds a named value from a variable, using the variable's own name: `DEBUG_VAR(N)` is `MakeVar("N", N)`.
 */
#define DEBUG_VAR(Name) MakeVar(#Name, Name)

// --- Settings and state ---
struct DebugState{
  int minType = LogTypeInfo;
  uint32_t muted = 0;
  uint32_t allowed = LogFieldMask;
  uint32_t forced = 0;
  uint32_t defaults[LogTypeCount] = {LogFields::parse("000110000"), LogFields::parse("000110000"), LogFields::parse("000110000"), LogFields::parse("100111011")};
  int colorMode = DebugStartColorMode;
  bool abortOnCritical = DebugStartAbort;
  uint64_t counts[LogTypeCount] = {0, 0, 0, 0};
  mutex lock;
};

inline DebugState& GetDebugState(){
  static DebugState State;
  return State;
}

inline int DebugClamp(int Value, int Low, int High){
  return Value < Low ? Low : (Value > High ? High : Value);
}

inline double DebugElapsed(){
  static const chrono::steady_clock::time_point Start = chrono::steady_clock::now();
  return chrono::duration<double>(chrono::steady_clock::now() - Start).count();
}

inline const double DebugStartMark = DebugElapsed();

inline const char* DebugTagName(int Type){
  switch(Type){
    case LogTypeInfo:
      return "INFO";
    case LogTypeWarning:
      return "WARNING";
    case LogTypeError:
      return "ERROR";
    default:
      return "CRITICAL";
  }
}

inline const char* DebugTypeColor(int Type){
  switch(Type){
    case LogTypeInfo:
      return "\033[36m";
    case LogTypeWarning:
      return "\033[33m";
    case LogTypeError:
      return "\033[31m";
    default:
      return "\033[1;97;41m";
  }
}

inline bool DebugUseColors(const DebugState& State){
  if(State.colorMode == 0)
    return false;
  if(State.colorMode == 1)
    return true;
#if defined(__unix__) || defined(__APPLE__)
  return isatty(fileno(stdout)) != 0;
#else
  return false;
#endif
}

inline string DebugBaseName(const char* Path){
  string Name = Path == nullptr ? "" : Path;
  size_t Cut = Name.find_last_of("/\\");
  if(Cut != string::npos)
    Name = Name.substr(Cut + 1);
  return Name;
}

inline int DebugThreadNumber(){
  static atomic<int> Next(0);
  thread_local int Number = ++Next;
  return Number;
}

inline string DebugClock(){
  auto Now = chrono::system_clock::now();
  time_t Seconds = chrono::system_clock::to_time_t(Now);
  int Millis = static_cast<int>(chrono::duration_cast<chrono::milliseconds>(Now.time_since_epoch()).count() % 1000);
  tm Local;
#if defined(_WIN32)
  localtime_s(&Local, &Seconds);
#else
  localtime_r(&Seconds, &Local);
#endif
  char Buffer[16];
  snprintf(Buffer, sizeof(Buffer), "%02d:%02d:%02d.%03d", Local.tm_hour, Local.tm_min, Local.tm_sec, Millis);
  return Buffer;
}

inline string DebugTypeName(const type_info& Info){
  string Name = Info.name();
#ifdef DEBUG_HAS_CXXABI
  int Status = 0;
  char* Demangled = abi::__cxa_demangle(Info.name(), nullptr, nullptr, &Status);
  if(Status == 0 && Demangled != nullptr)
    Name = Demangled;
  free(Demangled);
#endif
  DebugReplaceAll(Name, "std::__cxx11::", "");
  DebugReplaceAll(Name, "std::", "");
  DebugReplaceAll(Name, "basic_string<char, char_traits<char>, allocator<char> >", "string");
  size_t Pos = 0;
  while((Pos = Name.find(", allocator<", Pos)) != string::npos){
    size_t Open = Name.find('<', Pos);
    int Depth = 0;
    size_t End = Open;
    for(; End < Name.size(); End++){
      if(Name[End] == '<')
        Depth++;
      else if(Name[End] == '>'){
        Depth--;
        if(Depth == 0)
          break;
      }
    }
    Name.erase(Pos, End - Pos + 1);
  }
  DebugReplaceAll(Name, " >", ">");
  return Name;
}

inline uint32_t DebugEffectiveFields(uint32_t Requested, int Type, const DebugState& State){
  const uint32_t DefaultBit = LogFieldsDefault.bits;
  if(Requested & DefaultBit)
    Requested = State.defaults[Type] | (Requested & ~DefaultBit);
  Requested |= DebugCompileForce | State.forced;
  Requested &= DebugCompileAllow & State.allowed & LogFieldMask;
  return Requested;
}

inline string DebugFormat(int Type, uint32_t Fields, const string& Lib, const string& Function, const string& Message, const vector<DebugVar>& Values, const char* File, int Line){
  const bool Time = Fields & LogFieldTime.bits;
  const bool Elapsed = Fields & LogFieldElapsed.bits;
  const bool Thread = Fields & LogFieldThread.bits;
  const bool Library = Fields & LogFieldLibrary.bits;
  const bool Function_ = Fields & LogFieldFunction.bits;
  const bool Place = Fields & LogFieldPlace.bits;
  const bool Types = Fields & LogFieldTypes.bits;
  const bool Names = Fields & LogFieldNames.bits;
  const bool Vals = Fields & LogFieldValues.bits;
  ostringstream Out;
  if(Time || Elapsed){
    Out << '[';
    if(Time)
      Out << DebugClock();
    if(Time && Elapsed)
      Out << ' ';
    if(Elapsed)
      Out << '+' << fixed << setprecision(3) << DebugElapsed() << 's';
    Out << "] ";
  }
  Out << '[' << DebugTagName(Type) << "] ";
  if(Thread)
    Out << "[T" << DebugThreadNumber() << "] ";
  string Origin;
  if(Library)
    Origin += Lib;
  if(Function_){
    if(!Origin.empty() && !Function.empty())
      Origin += "::";
    Origin += Function;
  }
  string Where;
  if(Place && File != nullptr && File[0] != '\0')
    Where = DebugBaseName(File) + ":" + to_string(Line);
  if(!Origin.empty())
    Out << Origin;
  if(!Where.empty()){
    if(!Origin.empty())
      Out << ' ';
    Out << '(' << Where << ')';
  }
  if(!Origin.empty() || !Where.empty())
    Out << ": ";
  Out << Message;
  if(Types || Names || Vals)
    for(const DebugVar& Var : Values){
      string Part;
      if(Types && Var.type != nullptr)
        Part += DebugTypeName(*Var.type);
      if(Names){
        if(!Part.empty())
          Part += ' ';
        Part += Var.name;
      }
      if(Vals){
        if(!Part.empty())
          Part += " = ";
        Part += Var.value;
      }
      Out << "\n  " << Part;
    }
  return Out.str();
}

// --- Core function ---
/**
 * @brief The one logging call for everything. Writes one entry to the console, for example
 * `DebugLog(LogTypeError, "000110011", "Prime.h", "Factorize(Long)", "Argument must be at least 2.", {DEBUG_VAR(N)});`
 * The type chooses the tag and the color, the fields choose what is printed. The entry is always counted, then dropped if its type
 * is below the minimum set by `SetLogMinType`. With the compile flags (`NODEBUGINFO`, `NODEBUG_INFO`, ...) the call does nothing and is not counted.
 *
 * @param Type Severity: 0 info, 1 warning, 2 error, 3 critical (see `LogType`). Out of range values are clamped.
 * @param Fields Fields to show: a string like `"000110011"` (see `LogFields`), a combination like `LogFieldTime | LogFieldValues`, or `LogFieldsDefault`.
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}` or `{MakeVar("name", x)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void DebugLog(int Type, LogFields Fields, string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  Type = DebugClamp(Type, 0, LogTypeCount - 1);
  if(!DebugTypeCompiled(Type))
    return;
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.counts[Type]++;
  if(Type < State.minType || ((State.muted >> Type) & 1))
    return;
  const uint32_t Shown = DebugEffectiveFields(Fields.bits, Type, State);
  string Text = DebugFormat(Type, Shown, Lib, Function, Message, Values, File, Line);
  if(DebugUseColors(State))
    cout << DebugTypeColor(Type) << Text << "\033[0m\n";
  else
    cout << Text << '\n';
  if(Type >= LogTypeError)
    cout << flush;
  if(Type == LogTypeCritical && State.abortOnCritical){
    cout << flush;
    abort();
  }
}

// --- Short forms ---
/**
 * @brief Logs an information message with the default fields of the info type. Use it for normal events worth knowing about.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogInfo(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeInfo, LogFieldsDefault, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs a warning with the default fields of the warning type. Use it when the input is odd but was handled.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogWarning(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeWarning, LogFieldsDefault, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs an error with the default fields of the error type. Use it for wrong input or undefined behaviour that returns a safe value.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogError(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeError, LogFieldsDefault, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs a critical error with the default fields of the critical type. Use it when the program cannot continue correctly. The program stops after the entry if `SetLogAbortOnCritical(true)` was called.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogCritical(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeCritical, LogFieldsDefault, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs an information message with every field: time, elapsed time, thread, library, function, place of the call, and the type, name and value of each variable.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogInfoFull(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeInfo, LogFieldsAll, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs a warning with every field: time, elapsed time, thread, library, function, place of the call, and the type, name and value of each variable.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogWarningFull(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeWarning, LogFieldsAll, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs an error with every field: time, elapsed time, thread, library, function, place of the call, and the type, name and value of each variable.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogErrorFull(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeError, LogFieldsAll, Lib, Function, Message, Values, File, Line);
}

/**
 * @brief Logs a critical error with every field: time, elapsed time, thread, library, function, place of the call, and the type, name and value of each variable. The program stops after the entry if `SetLogAbortOnCritical(true)` was called.
 *
 * @param Lib Name of the library or file the entry comes from, for example `"Combinatorics.h"`.
 * @param Function Name of the function the entry comes from, for example `"Factorial(T)"`.
 * @param Message What happened.
 * @param Values Optional variables to show, `{DEBUG_VAR(N), DEBUG_VAR(K)}`. They are shown when the type, name or value field is on.
 * @param File Source file of the call. Filled in automatically, do not pass it.
 * @param Line Source line of the call. Filled in automatically, do not pass it.
 */
inline void LogCriticalFull(string Lib, string Function, string Message, vector<DebugVar> Values = {}, const char* File = DEBUG_CALL_FILE, int Line = DEBUG_CALL_LINE){
  DebugLog(LogTypeCritical, LogFieldsAll, Lib, Function, Message, Values, File, Line);
}

// --- Settings ---
/**
 * @brief Sets the lowest type that is printed. Lower types are still counted but not printed. (Entries removed by a compile flag are not counted.)
 *
 * @param Type Lowest printed type: 0 info, 1 warning, 2 error, 3 critical.
 */
inline void SetLogMinType(int Type){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.minType = DebugClamp(Type, 0, LogTypeCount - 1);
}

/**
 * @brief Turns one type on or off while the program runs, independently of the other types. A type that was removed with a compile flag
 * (`NODEBUGINFO`, `NODEBUG_INFO`, ...) can never be turned on: it stays off whatever is passed here. A type that is turned off is counted but not printed.
 *
 * @param Type Type to change: 0 info, 1 warning, 2 error, 3 critical.
 * @param Enabled `true` to print the type, `false` to hide it.
 */
inline void SetLogTypeEnabled(int Type, bool Enabled){
  Type = DebugClamp(Type, 0, LogTypeCount - 1);
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  if(Enabled)
    State.muted &= ~(uint32_t(1) << Type);
  else
    State.muted |= uint32_t(1) << Type;
}

/**
 * @brief Tells whether a type is currently printed: it must not be removed by a compile flag and must not be turned off with `SetLogTypeEnabled`.
 *
 * @param Type Type to ask about: 0 info, 1 warning, 2 error, 3 critical.
 * @return `true` if entries of this type are printed (the minimum type set by `SetLogMinType` is not looked at).
 */
inline bool IsLogTypeEnabled(int Type){
  Type = DebugClamp(Type, 0, LogTypeCount - 1);
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  return DebugTypeCompiled(Type) && !((State.muted >> Type) & 1);
}

/**
 * @brief Tells whether a type exists in this build, that is whether it was not removed by a compile flag.
 *
 * @param Type Type to ask about: 0 info, 1 warning, 2 error, 3 critical.
 * @return `false` if the type was compiled out.
 */
inline bool IsLogTypeCompiled(int Type){
  return DebugTypeCompiled(DebugClamp(Type, 0, LogTypeCount - 1));
}

/**
 * @brief Sets which fields may be shown at all. A field that is off here is never printed, whatever the entry asks for.
 * The default is every field. `SetLogFields("000110000")` limits all output to library and function.
 *
 * @param Allowed Allowed fields, a string like `"000110000"` or a combination of the `LogField...` constants.
 */
inline void SetLogFields(LogFields Allowed){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.allowed = Allowed.bits & LogFieldMask;
}

/**
 * @brief Sets which fields are always shown, even if the entry did not ask for them. The default is none.
 * `SetLogForceFields("100000000")` puts the time in front of every entry. Fields that are not allowed by `SetLogFields` stay hidden.
 *
 * @param Forced Fields to always show, a string like `"100000000"` or a combination of the `LogField...` constants.
 */
inline void SetLogForceFields(LogFields Forced){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.forced = Forced.bits & LogFieldMask;
}

/**
 * @brief Sets the fields used when an entry asks for `LogFieldsDefault` (this is what `LogInfo`, `LogWarning`, `LogError` and `LogCritical` do) for one type.
 * Defaults: `"000110000"` (library and function) for info, warning and error, `"100111011"` (time, library, function, place, names and values) for critical.
 *
 * @param Type Type to change: 0 info, 1 warning, 2 error, 3 critical.
 * @param Fields New default fields, a string like `"000110000"` or a combination of the `LogField...` constants.
 */
inline void SetLogDefaultFields(int Type, LogFields Fields){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.defaults[DebugClamp(Type, 0, LogTypeCount - 1)] = Fields.bits & LogFieldMask;
}

/**
 * @brief Chooses when colors are used.
 *
 * @param Mode 0 never, 1 always, 2 only when the output is a terminal (default).
 */
inline void SetLogColors(int Mode){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.colorMode = DebugClamp(Mode, 0, 2);
}

/**
 * @brief Chooses whether a critical entry stops the program after it is printed.
 *
 * @param Enabled `true` to call `abort()` after a critical entry, `false` to continue (default).
 */
inline void SetLogAbortOnCritical(bool Enabled){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  State.abortOnCritical = Enabled;
}

/**
 * @brief Prints a short table that says which character of the field string means what, with the current default fields of every type.
 */
inline void PrintLogFieldsLegend(){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  cout << "Log fields, one character each, left to right:\n";
  cout << "  1 Time  2 Elapsed  3 Thread  4 Library  5 Function  6 Place  7 Types  8 Names  9 Values\n";
  for(int i = 0; i < LogTypeCount; i++)
    cout << "  default of " << DebugTagName(i) << ": " << LogFields::fromBits(State.defaults[i]).toString() << '\n';
  cout << "  allowed: " << LogFields::fromBits(State.allowed).toString() << "  forced: " << LogFields::fromBits(State.forced).toString() << '\n';
}

// --- Counters ---
/**
 * @brief Returns how many entries of one type were logged, including the ones that were not printed.
 *
 * @param Type Type to count: 0 info, 1 warning, 2 error, 3 critical.
 * @return The number of entries of that type.
 */
inline uint64_t GetLogCount(int Type){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  return State.counts[DebugClamp(Type, 0, LogTypeCount - 1)];
}

/**
 * @brief Returns how many errors and critical errors were logged. Useful for tests that expect no errors.
 *
 * @return The number of errors plus critical errors.
 */
inline uint64_t GetLogErrors(){
  return GetLogCount(LogTypeError) + GetLogCount(LogTypeCritical);
}

/**
 * @brief Sets all counters back to zero.
 */
inline void ResetLogCounts(){
  DebugState& State = GetDebugState();
  lock_guard<mutex> Guard(State.lock);
  for(int i = 0; i < LogTypeCount; i++)
    State.counts[i] = 0;
}
