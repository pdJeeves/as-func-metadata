#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(LocalMask, PureFunctionHasNoMask) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "int add(int a, int b) { return a + b; }");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("add");
    ASSERT_NE(fn, nullptr);
    EXPECT_EQ(fn->GetMinLocalAccessMask(), asDWORD(0));
    EXPECT_FALSE(fn->GetLocalCallsDelegate());
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(LocalMask, CallsPureFunction) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "int wrapper(int a, int b) { return pureAdd(a, b); }");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("wrapper");
    ASSERT_NE(fn, nullptr);
    EXPECT_EQ(fn->GetMinLocalAccessMask(), MASK_PURE);
    EXPECT_FALSE(fn->GetLocalCallsDelegate());
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(LocalMask, CallsImpureFunction) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void wrapper() { print(\"hello\"); }");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("wrapper");
    ASSERT_NE(fn, nullptr);
    EXPECT_NE(fn->GetMinLocalAccessMask() & MASK_IMPURE, asDWORD(0));
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(LocalMask, CallsMixedFunctions) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void wrapper() { int x = pureAdd(1, 2); suspend(); }");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("wrapper");
    ASSERT_NE(fn, nullptr);
    EXPECT_NE(fn->GetMinLocalAccessMask() & MASK_PURE, asDWORD(0));
    EXPECT_NE(fn->GetMinLocalAccessMask() & MASK_SUSPEND, asDWORD(0));
    engine->ShutDownAndRelease();
}
