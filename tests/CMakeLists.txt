include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
)
FetchContent_MakeAvailable(googletest)

set(ADDON_SOURCES
    ${CMAKE_SOURCE_DIR}/add_on/scriptstdstring/scriptstdstring.cpp
)

add_executable(as_test_harness
    main.cpp
    test_helpers.cpp
    test_scaffold.cpp
    test_local_mask.cpp
    test_delegate.cpp
    test_halting.cpp
    test_transitive.cpp
    test_shared_interface.cpp
    test_serialization.cpp
    test_integration.cpp
    ${ADDON_SOURCES}
)

target_include_directories(as_test_harness PRIVATE
    ${CMAKE_SOURCE_DIR}/angelscript/include
    ${CMAKE_SOURCE_DIR}/angelscript/source
    ${CMAKE_SOURCE_DIR}/add_on/scriptstdstring
)

target_link_libraries(as_test_harness PRIVATE
    angelscript
    GTest::gtest
)

include(GoogleTest)
gtest_discover_tests(as_test_harness)
