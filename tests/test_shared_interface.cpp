#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(SharedInterface, SharedInterfaceCallIsDelegate) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "shared interface IFoo {\n"
        "  void doIt();\n"
        "}\n"
        "void callFoo(IFoo@ foo) {\n"
        "  foo.doIt();\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("callFoo");
    ASSERT_NE(fn, nullptr);
    // Shared interface -> transitive should treat as delegate (opaque)
    EXPECT_TRUE(fn->GetTransitiveCallsDelegate());
    engine->ShutDownAndRelease();
}

TEST(SharedInterface, NonSharedInterfaceNotDelegate) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "interface ILocal {\n"
        "  void doIt();\n"
        "}\n"
        "class Impl : ILocal {\n"
        "  void doIt() { print(\"hello\"); }\n"
        "}\n"
        "void callLocal(ILocal@ obj) {\n"
        "  obj.doIt();\n"
        "}\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *fn = mod->GetFunctionByName("callLocal");
    ASSERT_NE(fn, nullptr);
    // Non-shared interface with known implementations -> NOT delegate
    EXPECT_FALSE(fn->GetTransitiveCallsDelegate());
    // But should have MASK_IMPURE from Impl::doIt -> print
    EXPECT_NE(fn->GetMinTransitiveAccessMask() & MASK_IMPURE, asDWORD(0));
    engine->ShutDownAndRelease();
}
