# JUCE-independent DSP library: every signal-processing algorithm of ZSIA lives here, so it can be
# tested and rendered offline without the plugin framework.
add_library(zygote_stereo_dsp STATIC
    Engine/StereoEngine.cpp
    Analysis/StereoAnalyzer.cpp
    Centre/CentreExtractor.cpp
    Limiter/TruePeakLimiter.cpp
    StereoImager/Imager.cpp
    StereoRepair/PhaseAligner.cpp
    StereoRepair/Repair.cpp
    Doubler/Doubler.cpp
    VoiceDoubler/VoiceDoubler.cpp
    VoiceDoubler/VocalPerformer.cpp
    Assistant/Facts.cpp
    Assistant/FieldCells.cpp
    Assistant/Planner.cpp
    Assistant/Reading.cpp
    Assistant/Taste.cpp
    Assistant/Trial.cpp
)
target_include_directories(zygote_stereo_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
zygote_apply_compiler_options(zygote_stereo_dsp)
set_target_properties(zygote_stereo_dsp PROPERTIES FOLDER "ZYGOTE")
