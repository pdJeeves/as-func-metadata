#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(Transitive, DirectCallPropagatesMask) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void inner() { print(\"hi\"); }\n"
        "void outer() { inner(); }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *inner = mod->GetFunctionByName("inner");
    asIScriptFunction *outer = mod->GetFunctionByName("outer");
    EXPECT_NE(inner->GetMinLocalAccessMask() & MASK_IMPURE, asDWORD(0));
    EXPECT_EQ(outer->GetMinLocalAccessMask() & MASK_IMPURE, asDWORD(0));
    EXPECT_NE(outer->GetMinTransitiveAccessMask() & MASK_IMPURE, asDWORD(0));
    engine->ShutDownAndRelease();
}

TEST(Transitive, DelegatePropagates) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "funcdef void Callback();\n"
        "void callIt(Callback@ cb) { cb(); }\n"
        "void outer() { callIt(null); }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *callIt = mod->GetFunctionByName("callIt");
    asIScriptFunction *outer = mod->GetFunctionByName("outer");
    EXPECT_TRUE(callIt->GetLocalCallsDelegate());
    EXPECT_FALSE(outer->GetLocalCallsDelegate());
    EXPECT_TRUE(outer->GetTransitiveCallsDelegate());
    engine->ShutDownAndRelease();
}

TEST(Transitive, HaltingPropagatesWorstCase) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void infinite() { while(true) { } }\n"
        "void caller() { infinite(); }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *infinite = mod->GetFunctionByName("infinite");
    asIScriptFunction *caller = mod->GetFunctionByName("caller");
    // infinite loop should not be YES
    EXPECT_NE(infinite->GetLocalHalts(), asHALTS_YES);
    EXPECT_EQ(caller->GetLocalHalts(), asHALTS_YES);
    // caller's transitive halting should be at least as bad as infinite's
    EXPECT_NE(caller->GetTransitiveHalts(), asHALTS_YES);
    EXPECT_GE(caller->GetTransitiveHalts(), infinite->GetLocalHalts());
    engine->ShutDownAndRelease();
}

TEST(Transitive, RecursionIsUnknown) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void recurse(int n) {\n"
        "  if (n > 0) recurse(n - 1);\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("recurse");
    EXPECT_EQ(fn->GetTransitiveHalts(), asHALTS_UNKNOWN);
    engine->ShutDownAndRelease();
}

TEST(Transitive, MutualRecursion) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "void ping(int n) { if (n > 0) pong(n - 1); }\n"
        "void pong(int n) { if (n > 0) ping(n - 1); }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *ping = mod->GetFunctionByName("ping");
    asIScriptFunction *pong = mod->GetFunctionByName("pong");
    EXPECT_EQ(ping->GetTransitiveHalts(), asHALTS_UNKNOWN);
    EXPECT_EQ(pong->GetTransitiveHalts(), asHALTS_UNKNOWN);
    engine->ShutDownAndRelease();
}

TEST(Transitive, PureFunctionChain) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "int a(int x) { return pureAdd(x, 1); }\n"
        "int b(int x) { return a(x); }\n"
        "int c(int x) { return b(x); }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("c");
    EXPECT_EQ(fn->GetMinTransitiveAccessMask(), MASK_PURE);
    EXPECT_FALSE(fn->GetTransitiveCallsDelegate());
    EXPECT_EQ(fn->GetTransitiveHalts(), asHALTS_YES);
    engine->ShutDownAndRelease();
}
