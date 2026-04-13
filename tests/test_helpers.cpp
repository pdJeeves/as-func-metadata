#include "test_helpers.h"
#include <cassert>
#include <cstdio>

// ----- Globals for testing impurity -----
static int s_globalValue = 0;

static int ScriptGetGlobal() { return s_globalValue; }
static void ScriptSetGlobal(int v) { s_globalValue = v; }

// ----- Pure function -----
static int ScriptPureAdd(int a, int b) { return a + b; }

// ----- Suspend function -----
static void ScriptSuspend() {
    asIScriptContext *ctx = asGetActiveContext();
    if (ctx) ctx->Suspend();
}

// ----- Print -----
static PrintCapture s_capture;
PrintCapture &GetPrintCapture() { return s_capture; }

static void ScriptPrint(const std::string &msg) {
    s_capture.lines.push_back(msg);
}

// ----- Message callback -----
static void MessageCallback(const asSMessageInfo *msg, void *) {
    const char *type = "ERR ";
    if (msg->type == asMSGTYPE_WARNING) type = "WARN";
    else if (msg->type == asMSGTYPE_INFORMATION) type = "INFO";
    fprintf(stderr, "%s (%d, %d) : %s : %s\n",
            msg->section, msg->row, msg->col, type, msg->message);
}

// ----- Engine creation -----

asIScriptEngine *CreateMetadataTestEngine() {
    asIScriptEngine *engine = asCreateScriptEngine();
    assert(engine != nullptr);

    int r;
    r = engine->SetMessageCallback(asFUNCTION(MessageCallback), nullptr, asCALL_CDECL);
    assert(r >= 0);

    RegisterStdString(engine);

    // Register pure function (MASK_PURE)
    engine->SetDefaultAccessMask(MASK_PURE);
    r = engine->RegisterGlobalFunction(
        "int pureAdd(int, int)",
        asFUNCTION(ScriptPureAdd), asCALL_CDECL);
    assert(r >= 0);

    // Register impure functions (MASK_IMPURE)
    engine->SetDefaultAccessMask(MASK_IMPURE);
    r = engine->RegisterGlobalFunction(
        "void print(const string &in)",
        asFUNCTION(ScriptPrint), asCALL_CDECL);
    assert(r >= 0);
    r = engine->RegisterGlobalFunction(
        "int getGlobal()",
        asFUNCTION(ScriptGetGlobal), asCALL_CDECL);
    assert(r >= 0);
    r = engine->RegisterGlobalFunction(
        "void setGlobal(int)",
        asFUNCTION(ScriptSetGlobal), asCALL_CDECL);
    assert(r >= 0);

    // Register suspend function (MASK_SUSPEND)
    engine->SetDefaultAccessMask(MASK_SUSPEND);
    r = engine->RegisterGlobalFunction(
        "void suspend()",
        asFUNCTION(ScriptSuspend), asCALL_CDECL);
    assert(r >= 0);

    // Reset to all-access
    engine->SetDefaultAccessMask(MASK_ALL);

    return engine;
}

// ----- Compile helper -----

asIScriptModule *CompileModule(asIScriptEngine *engine,
                               const char *moduleName,
                               const char *code,
                               asDWORD accessMask) {
    asIScriptModule *mod = engine->GetModule(moduleName, asGM_ALWAYS_CREATE);
    mod->SetAccessMask(accessMask);
    int r = mod->AddScriptSection("script", code);
    if (r < 0) return nullptr;
    r = mod->Build();
    if (r < 0) return nullptr;
    return mod;
}

asEContextState CompileAndRun(asIScriptEngine *engine,
                              const char *code,
                              const char *entryPoint) {
    asIScriptModule *mod = CompileModule(engine, "test", code);
    if (!mod) return asEXECUTION_ERROR;

    asIScriptFunction *func = mod->GetFunctionByDecl(entryPoint);
    if (!func) return asEXECUTION_ERROR;

    asIScriptContext *ctx = engine->CreateContext();
    ctx->Prepare(func);
    asEContextState state = (asEContextState)ctx->Execute();
    ctx->Release();
    return state;
}
