#pragma once

#include <angelscript.h>
#include <scriptstdstring.h>
#include <string>
#include <vector>

// Access mask bit definitions for testing
constexpr asDWORD MASK_PURE    = 0x1;  // Default — pure functions
constexpr asDWORD MASK_SUSPEND = 0x2;  // Functions that may suspend
constexpr asDWORD MASK_IMPURE  = 0x4;  // Functions with side effects
constexpr asDWORD MASK_ALL     = 0xFFFFFFFF;

// Captured print output
struct PrintCapture {
    std::vector<std::string> lines;
    void clear() { lines.clear(); }
};

PrintCapture &GetPrintCapture();

// Create an engine with access-mask-tagged functions:
//   - print(string)          -> MASK_IMPURE
//   - suspend()              -> MASK_SUSPEND
//   - pureAdd(int,int)->int  -> MASK_PURE
//   - getGlobal()->int       -> MASK_IMPURE
//   - setGlobal(int)         -> MASK_IMPURE
// Caller must release the returned engine.
asIScriptEngine *CreateMetadataTestEngine();

// Compile a module with the given access mask, return the module.
// Returns nullptr on compile failure.
asIScriptModule *CompileModule(asIScriptEngine *engine,
                               const char *moduleName,
                               const char *code,
                               asDWORD accessMask = MASK_ALL);

// Compile and run, returning context state.
asEContextState CompileAndRun(asIScriptEngine *engine,
                              const char *code,
                              const char *entryPoint = "void main()");
