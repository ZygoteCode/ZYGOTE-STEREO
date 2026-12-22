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

# zystereo_ui_snapshot: renders the editor off-screen to a PNG (layout review without a host).
if (ZYGOTE_BUILD_PLUGIN)
    add_executable(zystereo_ui_snapshot UISnapshot/Main.cpp)
    target_link_libraries(zystereo_ui_snapshot PRIVATE zystereo_plugin_shared)
    set_target_properties(zystereo_ui_snapshot PROPERTIES FOLDER "ZYGOTE")
endif()
