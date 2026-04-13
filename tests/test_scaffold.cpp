#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(Scaffold, EngineCreates) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    ASSERT_NE(engine, nullptr);
    engine->ShutDownAndRelease();
}

TEST(Scaffold, CompileAndRunWorks) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asEContextState state = CompileAndRun(engine,
        "void main() { int x = pureAdd(1, 2); }");
    EXPECT_EQ(state, asEXECUTION_FINISHED);
    engine->ShutDownAndRelease();
}

TEST(Scaffold, AccessMaskWorks) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    // Module with only MASK_PURE should not see print()
    asIScriptModule *mod = CompileModule(engine, "pure_only",
        "void main() { print(\"hello\"); }", MASK_PURE);
    EXPECT_EQ(mod, nullptr);  // should fail to compile
    engine->ShutDownAndRelease();
}
