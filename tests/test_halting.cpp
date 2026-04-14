#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(Halting, NoLoopsHalts) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "int foo() { return pureAdd(1, 2); }");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(Halting, ConstBoundForLoopHalts) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "int foo() {\n"
        "  int sum = 0;\n"
        "  for (int i = 0; i < 10; i++) sum += i;\n"
        "  return sum;\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    // Either YES or UNKNOWN is acceptable
    EXPECT_NE(fn->GetLocalHalts(), asHALTS_NO);
    engine->ShutDownAndRelease();
}

TEST(Halting, WhileTrueIsNotYes) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    // Infinite loop — should never be classified as halting
    asIScriptModule *mod = CompileModule(engine, "test",
        "void foo() {\n"
        "  while (true) { }\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    // May be NO or UNKNOWN depending on bytecode optimizer, but never YES
    EXPECT_NE(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(Halting, WhileTrueWithCallIsNotYes) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void foo() {\n"
        "  while (true) { setGlobal(1); }\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    // May be NO or UNKNOWN depending on bytecode, but never YES
    EXPECT_NE(fn->GetLocalHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}

TEST(Halting, WhileTrueWithBreakIsUnknown) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void foo() {\n"
        "  while (true) {\n"
        "    if (getGlobal() > 0) break;\n"
        "  }\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_UNKNOWN);
    engine->ShutDownAndRelease();
}

TEST(Halting, ExternalConditionLoopIsUnknown) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void foo() {\n"
        "  while (getGlobal() == 0) { }\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    EXPECT_EQ(fn->GetLocalHalts(), asHALTS_UNKNOWN);
    engine->ShutDownAndRelease();
}
