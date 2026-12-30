include(Catch)

# DSP tests of the JUCE-independent library.
add_executable(zystereo_tests
    Support/AllocationCounter.cpp
    Unit/PrimitivesTests.cpp
    Unit/EngineTests.cpp
    Unit/ModuleTests.cpp
    Unit/AnalysisTests.cpp
    Unit/DoublingTests.cpp
    Unit/Engine3Tests.cpp
    Unit/AssistantTests.cpp
)
target_include_directories(zystereo_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(zystereo_tests PRIVATE zygote_stereo_dsp Catch2::Catch2WithMain)
zygote_apply_compiler_options(zystereo_tests)
set_target_properties(zystereo_tests PROPERTIES FOLDER "ZYGOTE/Tests")
catch_discover_tests(zystereo_tests DISCOVERY_MODE PRE_TEST)

# Plugin integration tests: processor, parameters, state, bus layouts, presets (JUCE side).
if (ZYGOTE_BUILD_PLUGIN)
    add_executable(zystereo_plugin_tests Integration/PluginTests.cpp)
    target_link_libraries(zystereo_plugin_tests PRIVATE zystereo_plugin_shared Catch2::Catch2WithMain)
    set_target_properties(zystereo_plugin_tests PROPERTIES FOLDER "ZYGOTE/Tests")
    catch_discover_tests(zystereo_plugin_tests DISCOVERY_MODE PRE_TEST)
endif()
