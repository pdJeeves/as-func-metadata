#include "test_helpers.h"
#include <gtest/gtest.h>

TEST(Serialization, SaveAndRestorePreservesMetadata) {
    asIScriptEngine *engine = CreateMetadataTestEngine();

    asIScriptModule *mod = CompileModule(engine, "test",
        "void impureFunc() { print(\"hi\"); }\n"
        "funcdef void CB();\n"
        "void delegateFunc(CB@ cb) { cb(); }\n"
        "void pureFunc() { int x = pureAdd(1, 2); }\n"
        "void caller() { impureFunc(); }\n");
    ASSERT_NE(mod, nullptr);

    // Capture metadata before save
    asIScriptFunction *impure = mod->GetFunctionByName("impureFunc");
    asIScriptFunction *delegateF = mod->GetFunctionByName("delegateFunc");
    asIScriptFunction *pure = mod->GetFunctionByName("pureFunc");
    asIScriptFunction *caller = mod->GetFunctionByName("caller");

    asDWORD impureLocalMask = impure->GetMinLocalAccessMask();
    asDWORD impureTransMask = impure->GetMinTransitiveAccessMask();
    bool delegateLocal = delegateF->GetLocalCallsDelegate();
    bool delegateTrans = delegateF->GetTransitiveCallsDelegate();
    int pureLocalHalt = pure->GetLocalHalts();
    int callerTransHalt = caller->GetTransitiveHalts();
    asDWORD callerTransMask = caller->GetMinTransitiveAccessMask();

    // Save bytecode
    CBytecodeStream stream;
    int r = mod->SaveByteCode(&stream);
    ASSERT_GE(r, 0);

    // Load into a new module
    asIScriptModule *mod2 = engine->GetModule("test2", asGM_ALWAYS_CREATE);
    mod2->SetAccessMask(MASK_ALL);
    r = mod2->LoadByteCode(&stream);
    ASSERT_GE(r, 0);

    // Verify metadata is preserved
    asIScriptFunction *impure2 = mod2->GetFunctionByName("impureFunc");
    EXPECT_EQ(impure2->GetMinLocalAccessMask(), impureLocalMask);
    EXPECT_EQ(impure2->GetMinTransitiveAccessMask(), impureTransMask);

    asIScriptFunction *delegate2 = mod2->GetFunctionByName("delegateFunc");
    EXPECT_EQ(delegate2->GetLocalCallsDelegate(), delegateLocal);
    EXPECT_EQ(delegate2->GetTransitiveCallsDelegate(), delegateTrans);

    asIScriptFunction *pure2 = mod2->GetFunctionByName("pureFunc");
    EXPECT_EQ(pure2->GetLocalHalts(), pureLocalHalt);

    asIScriptFunction *caller2 = mod2->GetFunctionByName("caller");
    EXPECT_EQ(caller2->GetTransitiveHalts(), callerTransHalt);
    EXPECT_EQ(caller2->GetMinTransitiveAccessMask(), callerTransMask);

    engine->ShutDownAndRelease();
}
