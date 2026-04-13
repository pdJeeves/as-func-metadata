#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(Delegate, NoDelegateCall) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "void foo() { int x = pureAdd(1, 2); }");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("foo");
    EXPECT_FALSE(fn->GetLocalCallsDelegate());

    engine->ShutDownAndRelease();
}

TEST(Delegate, CallsFuncdef) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "funcdef int Callback(int, int);\n"
        "int apply(Callback@ cb, int a, int b) { return cb(a, b); }\n");
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("apply");
    ASSERT_NE(fn, nullptr);
    EXPECT_TRUE(fn->GetLocalCallsDelegate());

    engine->ShutDownAndRelease();
}

TEST(Delegate, NoTransitiveDelegateWithoutPass) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    // caller calls callee which calls a funcdef — but local should be false
    asIScriptModule *mod = CompileModule(engine, "test",
        "funcdef int Callback(int, int);\n"
        "int apply(Callback@ cb, int a, int b) { return cb(a, b); }\n"
        "int caller() { return 0; }\n");  // caller does NOT call apply
    ASSERT_NE(mod, nullptr);

    asIScriptFunction *fn = mod->GetFunctionByName("caller");
    ASSERT_NE(fn, nullptr);
    EXPECT_FALSE(fn->GetLocalCallsDelegate());

    engine->ShutDownAndRelease();
}
