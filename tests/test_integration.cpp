#include "test_helpers.h"
#include <gtest/gtest.h>

// Helper: returns true if the function is safe for a callback
static bool IsSafeCallback(asIScriptFunction *fn) {
    if (fn->GetTransitiveCallsDelegate()) return false;
    if (fn->GetMinTransitiveAccessMask() & MASK_SUSPEND) return false;
    if (fn->GetMinTransitiveAccessMask() & MASK_IMPURE) return false;
    if (fn->GetTransitiveHalts() != asHALTS_YES) return false;
    return true;
}

TEST(Integration, PureComparatorIsSafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "int compare(int a, int b) { return a - b; }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_TRUE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, ComparatorCallingSuspendIsUnsafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "int compare(int a, int b) { suspend(); return a - b; }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_FALSE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, ComparatorWithSideEffectsIsUnsafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "int compare(int a, int b) { print(\"cmp\"); return a - b; }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_FALSE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, ComparatorWithInfiniteLoopIsUnsafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "int compare(int a, int b) { while(true) {} return 0; }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_FALSE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, ComparatorCallingDelegateIsUnsafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "funcdef int Transform(int);\n"
        "int compare(int a, int b, Transform@ t) { return t(a) - t(b); }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_FALSE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, TransitiveUnsafety) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "void doSideEffect() { setGlobal(42); }\n"
        "int helper(int x) { doSideEffect(); return x; }\n"
        "int compare(int a, int b) { return helper(a) - helper(b); }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_FALSE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}

TEST(Integration, PureHelperChainIsSafe) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "int abs(int x) { return x >= 0 ? x : -x; }\n"
        "int compare(int a, int b) { return abs(a) - abs(b); }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("compare");
    EXPECT_TRUE(IsSafeCallback(fn));

    engine->ShutDownAndRelease();
}
