# ------------------------------------------------------------------------------
#  Shared plugin code: an INTERFACE library holding the processor, editor, parameter and preset
#  sources, so that the plugin target and the integration tests compile exactly the same code.
# ------------------------------------------------------------------------------
add_library(zystereo_plugin_shared INTERFACE)

# Factory presets are embedded in the binary so the plugin never depends on installed files.
file(GLOB_RECURSE ZYGOTE_FACTORY_PRESET_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/presets/factory/*.json")
if (ZYGOTE_FACTORY_PRESET_FILES)
    juce_add_binary_data(zystereo_factory_presets
        HEADER_NAME ZygoteStereoFactoryPresets.h
        NAMESPACE ZygoteStereoFactoryPresets
        SOURCES ${ZYGOTE_FACTORY_PRESET_FILES})
    set_target_properties(zystereo_factory_presets PROPERTIES FOLDER "ZYGOTE")
    target_link_libraries(zystereo_plugin_shared INTERFACE zystereo_factory_presets)
endif()

target_sources(zystereo_plugin_shared INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/PluginProcessor/PluginProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/PluginEditor/PluginEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Parameters/ParameterLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Presets/PresetManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Utilities/EditHistory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Utilities/ProcessorLoad.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Assistant/AssistantController.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PresetBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/ZygoteLookAndFeel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/Controls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/Scope.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/AssistantPanel.cpp"
)

target_include_directories(zystereo_plugin_shared INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_definitions(zystereo_plugin_shared INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    ZYGOTE_VERSION_STRING="${PROJECT_VERSION}"
)

target_link_libraries(zystereo_plugin_shared INTERFACE
    zygote_stereo_dsp
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# ------------------------------------------------------------------------------
#  Plugin target: VST3 only (no AU, AAX, LV2 or standalone, by specification).
# ------------------------------------------------------------------------------
juce_add_plugin(ZygoteStereo
    COMPANY_NAME                "ZygoteCode"
    COMPANY_WEBSITE             "https://github.com/ZygoteCode/ZYGOTE-STEREO"
    BUNDLE_ID                   "com.zygotecode.zygotestereo"
    PLUGIN_MANUFACTURER_CODE    Zygt
    PLUGIN_CODE                 ZgSt
    PRODUCT_NAME                "ZYGOTE STEREO"
    PLUGIN_NAME                 "ZYGOTE STEREO"
    DESCRIPTION                 "Stereo imaging, repair, shaping and doubling"
    VERSION                     "${PROJECT_VERSION}"
    FORMATS                     VST3
    VST3_CATEGORIES             Fx Spatial
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     ${ZYGOTE_COPY_PLUGIN}
    VST3_AUTO_MANIFEST          TRUE
)

target_link_libraries(ZygoteStereo PRIVATE zystereo_plugin_shared)
set_target_properties(ZygoteStereo PROPERTIES FOLDER "ZYGOTE")
