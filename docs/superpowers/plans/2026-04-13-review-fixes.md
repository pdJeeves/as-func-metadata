# Code Review Fixes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Address all 11 code review findings from the second review pass.

**Architecture:** Targeted fixes across 4 files in the AngelScript source and 2 test files. No new files needed.

**Tech Stack:** C++, AngelScript internals, GTest

**Build command:** `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata`
**Test command:** `/home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`

---

### Task 1: Add `asBC_ALLOC` to the call graph (Critical #1)

**Files:**
- Modify: `angelscript/source/as_module.cpp:1900-1965` (Phase 1 bytecode scan)
- Test: `tests/test_transitive.cpp`

The `asBC_ALLOC` instruction calls a constructor/factory. Its function ID is at `asBC_INTARG(&bc[n] + AS_PTR_SIZE)`. It may be 0 (for value types with no constructor), so we must skip those.

- [ ] **Step 1: Write failing test in `tests/test_transitive.cpp`**

Add after the `PureFunctionChain` test:

```cpp
TEST(Transitive, ConstructorPropagatesMask) {
    asIScriptEngine *engine = CreateMetadataTestEngine();
    asIScriptModule *mod = CompileModule(engine, "test",
        "class Foo {\n"
        "  Foo() { print(\"constructed\"); }\n"
        "}\n"
        "void builder() { Foo f; }\n");
    ASSERT_NE(mod, nullptr);
    asIScriptFunction *builder = mod->GetFunctionByName("builder");
    // builder itself doesn't call print, but the constructor does
    EXPECT_EQ(builder->GetMinLocalAccessMask() & MASK_IMPURE, asDWORD(0));
    EXPECT_NE(builder->GetMinTransitiveAccessMask() & MASK_IMPURE, asDWORD(0));
    engine->ShutDownAndRelease();
}
```

- [ ] **Step 2: Run test to verify it fails**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness --gtest_filter=Transitive.ConstructorPropagatesMask`
Expected: FAIL — `builder`'s transitive mask won't include `MASK_IMPURE` because `asBC_ALLOC` isn't in the call graph.

- [ ] **Step 3: Add `asBC_ALLOC` handling to Phase 1 in `as_module.cpp`**

In `angelscript/source/as_module.cpp`, after the `asBC_CALLBND` block (around line 1963) and before the `n += instrSize;` line, add:

```cpp
else if (op == asBC_ALLOC)
{
    // ALLOC calls a constructor/factory. Function ID is at offset AS_PTR_SIZE.
    // A funcId of 0 means no constructor (plain value type allocation).
    int funcId = asBC_INTARG(&bc[n + AS_PTR_SIZE]);
    if (funcId > 0)
    {
        asSMapNode<int, asUINT> *cursor = 0;
        if (funcIdToIndex.MoveTo(&cursor, funcId))
            callees[i].PushLast(funcIdToIndex.GetValue(cursor));
    }
}
```

- [ ] **Step 4: Run test to verify it passes**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness --gtest_filter=Transitive.ConstructorPropagatesMask`
Expected: PASS

- [ ] **Step 5: Run full test suite**

Run: `/home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`
Expected: All 33 tests pass (32 existing + 1 new).

- [ ] **Step 6: Commit**

```bash
git add angelscript/source/as_module.cpp tests/test_transitive.cpp
git commit -m "fix: add asBC_ALLOC to call graph for constructor propagation"
```

---

### Task 2: Change halting field types from `int` to `int8_t` (Important #3)

**Files:**
- Modify: `angelscript/source/as_scriptfunction.h:341-342`

The fields are declared as `int` but only hold values 0-2. The getters already cast to `asEHalts`. Using `int8_t` matches the serialization width (1 byte each) and saves 6 bytes per function.

We can't use `asEHalts` directly because the deserialization code assigns integer values after clamping, and some internal code uses `>` comparisons — `int8_t` keeps both working without casts everywhere.

- [ ] **Step 1: Change field types in `as_scriptfunction.h`**

Change lines 341-342 from:
```cpp
int                          localHalts;      // asEHalts
int                          transitiveHalts; // asEHalts
```
to:
```cpp
int8_t                       localHalts;      // asEHalts
int8_t                       transitiveHalts; // asEHalts
```

- [ ] **Step 2: Build and run all tests**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`
Expected: All tests pass. No code changes needed elsewhere — `int8_t` promotes to `int` in comparisons and the getters already cast to `asEHalts`.

- [ ] **Step 3: Commit**

```bash
git add angelscript/source/as_scriptfunction.h
git commit -m "refactor: change halting fields from int to int8_t to match serialization width"
```

---

### Task 3: Deduplicate callee edges (Important #4)

**Files:**
- Modify: `angelscript/source/as_module.cpp:1965-1967` (after Phase 1 loop)

After building each function's callee list, sort and deduplicate it. This reduces work in Phase 3 (fixed-point iteration) and Phase 4 (Tarjan).

- [ ] **Step 1: Add deduplication after the Phase 1 bytecode scan loop**

In `as_module.cpp`, after the inner `for (asUINT n = 0; n < bcLen; )` loop closes (around line 1965) but still inside the outer `for (asUINT i = 0; i < funcCount; i++)` loop, add:

```cpp
// Deduplicate callee list to avoid redundant work in fixed-point iteration
if (callees[i].GetLength() > 1)
{
    callees[i].Sort([](const asUINT &a, const asUINT &b) -> int {
        return (a < b) ? -1 : (a > b) ? 1 : 0;
    });
    asUINT write = 1;
    for (asUINT r = 1; r < callees[i].GetLength(); r++)
    {
        if (callees[i][r] != callees[i][write - 1])
            callees[i][write++] = callees[i][r];
    }
    callees[i].SetLength(write);
}
```

Note: Check whether `asCArray::Sort` accepts a comparator lambda. If not, use a manual insertion sort or just a simple O(n^2) unique filter:

```cpp
// Deduplicate callee list to avoid redundant work in fixed-point iteration
for (asUINT d = 0; d < callees[i].GetLength(); d++)
{
    for (asUINT e = d + 1; e < callees[i].GetLength(); )
    {
        if (callees[i][e] == callees[i][d])
        {
            callees[i].RemoveIndex(e);
        }
        else
            e++;
    }
}
```

The second approach is simpler and correct for the expected callee counts (typically < 50). The O(n^2) dedup is negligible compared to the rest of the analysis.

- [ ] **Step 2: Build and run all tests**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`
Expected: All tests pass — behavior unchanged, just fewer redundant edges.

- [ ] **Step 3: Commit**

```bash
git add angelscript/source/as_module.cpp
git commit -m "perf: deduplicate callee edges in call graph"
```

---

### Task 4: Simplify halting decision tree (Suggestion #7)

**Files:**
- Modify: `angelscript/source/as_compiler.cpp:504-511`

The current 4-branch decision tree has a redundant check. `hasConditionalBackwardJump` implies `hasConditionalJump`, so the explicit `hasConditionalBackwardJump` branch can be merged into the fallthrough.

- [ ] **Step 1: Simplify the halting classification**

Change lines 504-511 from:
```cpp
if (!hasBackwardJump && !hasConditionalBackwardJump)
    outFunc->localHalts = asHALTS_YES;
else if (hasConditionalBackwardJump)
    outFunc->localHalts = asHALTS_UNKNOWN;
else if (hasBackwardJump && !hasConditionalJump)
    outFunc->localHalts = asHALTS_NO;
else
    outFunc->localHalts = asHALTS_UNKNOWN;
```

to:
```cpp
if (!hasBackwardJump && !hasConditionalBackwardJump)
    outFunc->localHalts = asHALTS_YES;
else if (hasBackwardJump && !hasConditionalJump)
    outFunc->localHalts = asHALTS_NO;    // unconditional backward jump, no conditional jumps at all
else
    outFunc->localHalts = asHALTS_UNKNOWN;
```

- [ ] **Step 2: Build and run all tests**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`
Expected: All tests pass — logic is equivalent.

- [ ] **Step 3: Commit**

```bash
git add angelscript/source/as_compiler.cpp
git commit -m "refactor: simplify halting analysis decision tree"
```

---

### Task 5: Add ordering comment and `AS_NO_COMPILER` comment (Suggestions #5, #10)

**Files:**
- Modify: `angelscript/source/as_module.h`
- Modify: `angelscript/source/as_module.cpp`

Two small documentation fixes.

- [ ] **Step 1: Add comment to `ComputeTransitiveFunctionMetadata` declaration in `as_module.h`**

In `as_module.h`, before the `ComputeTransitiveFunctionMetadata` declaration (around line 190), ensure the `#ifndef AS_NO_COMPILER` block has context:

```cpp
#ifndef AS_NO_COMPILER
	// Called after Build() completes, so all class types and function bodies are finalized.
	// Metadata is stored in function fields and persists through serialization,
	// so this is not needed in compiler-free (load-only) builds.
	void ComputeTransitiveFunctionMetadata();
```

- [ ] **Step 2: Add ordering comment in Phase 1 interface resolution in `as_module.cpp`**

In `as_module.cpp`, add a comment before the non-shared interface class search (around line 1921):

```cpp
// Non-shared interface - find all implementations in this module.
// This is safe because ComputeTransitiveFunctionMetadata runs after
// Build() completes, so m_classTypes contains all declared classes.
```

- [ ] **Step 3: Build and run all tests**

Run: `make -j8 -C /home/anyuser/Developer/Build/as-func-metadata && /home/anyuser/Developer/Build/as-func-metadata/tests/as_test_harness`
Expected: All tests pass — comments only.

- [ ] **Step 4: Commit**

```bash
git add angelscript/source/as_module.h angelscript/source/as_module.cpp
git commit -m "docs: add ordering and AS_NO_COMPILER comments to transitive analysis"
```

---

## Issues NOT addressed (intentionally)

**#2 (Audit `asBC_CALLSYS` paths):** Audited during planning. Access mask accumulation happens in 3 places in `as_compiler.cpp` (method resolution at line 10660, operator resolution at line 15251, `PerformFunctionCall` at line 17582) plus 6 places in `as_builder.cpp` (property access, type access, function resolution). This covers all codegen paths. No fix needed.

**#6 (`m_accessMaskAccumulator` visibility):** Consistent with existing AngelScript style where tightly-coupled internal classes access each other's members directly. Adding a setter would deviate from conventions. No fix needed.

**#8 (Serialization versioning):** The bytecode format has no internal versioning mechanism — AngelScript relies on external version tracking. Adding one would be a larger design change outside the scope of this feature. No fix needed.

**#11 (`asCMap` lookup performance):** O(log n) per bytecode call instruction is negligible for real module sizes. An indexed array optimization would require knowing the function ID range, which is sparse. Not worth the complexity. No fix needed.
