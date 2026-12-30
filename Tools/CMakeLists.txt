# zystereo_render: offline renderer driven by the Python validation harness (validation/).
add_executable(zystereo_render RenderTool/Main.cpp RenderTool/WavFile.cpp)
target_include_directories(zystereo_render PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(zystereo_render PRIVATE zygote_stereo_dsp)
zygote_apply_compiler_options(zystereo_render)
set_target_properties(zystereo_render PROPERTIES FOLDER "ZYGOTE")

# zystereo_perf: CPU cost of the engine per configuration and quality mode.
add_executable(zystereo_perf PerfTool/Main.cpp)
target_link_libraries(zystereo_perf PRIVATE zygote_stereo_dsp)
zygote_apply_compiler_options(zystereo_perf)
set_target_properties(zystereo_perf PROPERTIES FOLDER "ZYGOTE")

# zystereo_assist: the assistant on a file, for its examination (validation/examine_assistant.py).
find_package(Threads REQUIRED)
add_executable(zystereo_assist AssistTool/Main.cpp RenderTool/WavFile.cpp)
target_include_directories(zystereo_assist PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(zystereo_assist PRIVATE zygote_stereo_dsp Threads::Threads)
zygote_apply_compiler_options(zystereo_assist)
set_target_properties(zystereo_assist PROPERTIES FOLDER "ZYGOTE")

# zystereo_ui_snapshot: renders the editor off-screen to a PNG (layout review without a host).
if (ZYGOTE_BUILD_PLUGIN)
    add_executable(zystereo_ui_snapshot UISnapshot/Main.cpp)
    target_link_libraries(zystereo_ui_snapshot PRIVATE zystereo_plugin_shared)
    set_target_properties(zystereo_ui_snapshot PROPERTIES FOLDER "ZYGOTE")
endif()

# zystereo_bench_host: minimal offline VST3 host for comparisons at equal settings (benchmarks/).
# Loads ZYGOTE STEREO's own bundle and other installed VST3 plug-ins through the same code path.
if (ZYGOTE_BUILD_PLUGIN)
    add_executable(zystereo_bench_host BenchHost/Main.cpp RenderTool/WavFile.cpp)
    target_include_directories(zystereo_bench_host PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(zystereo_bench_host PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(zystereo_bench_host PRIVATE
        juce::juce_audio_processors juce::juce_recommended_config_flags)
    set_target_properties(zystereo_bench_host PROPERTIES FOLDER "ZYGOTE")
endif()
