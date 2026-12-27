cmake_minimum_required(VERSION 3.22)
project(OSTFStudio VERSION 1.0.0 LANGUAGES C CXX)
set(OSTF_STUDIO_ALPHA_NUMBER 4)
if(NOT DEFINED OSTF_STUDIO_DISPLAY_VERSION)
    set(OSTF_STUDIO_DISPLAY_VERSION "${PROJECT_VERSION}-public-alpha.${OSTF_STUDIO_ALPHA_NUMBER}")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OSTF_STUDIO_BUILD_GUI "Build JUCE desktop UI prototype" ON)
option(OSTF_STUDIO_ENABLE_ASIO "Compile the Windows ASIO backend using JUCE's bundled headers" ON)

enable_testing()
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME ostf_sdk_pin COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ostf_sdk.py")
    add_test(NAME ostf_scale_guide_catalogue COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/scale_guide_catalogue.py")
    add_test(NAME ostf_caged_guide_catalogue COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/caged_guide_catalogue.py")
    add_test(NAME ostf_chord_voicing_guide_catalogue COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/chord_voicing_guide_catalogue.py")
endif()
add_library(ostf_studio_core STATIC src/core/TimelineModel.cpp src/core/AudioPitchWarp.cpp)
target_include_directories(ostf_studio_core PRIVATE third_party/signalsmith)
target_include_directories(ostf_studio_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ostf_studio_core PUBLIC cxx_std_20)

add_executable(ostf_studio_core_tests tests/timeline_model_tests.cpp)
target_link_libraries(ostf_studio_core_tests PRIVATE ostf_studio_core)
add_test(NAME ostf_studio_core_tests COMMAND ostf_studio_core_tests)

add_executable(ostf_sequence_plan_tests tests/sequence_plan_tests.cpp)
target_include_directories(ostf_sequence_plan_tests PRIVATE src)
add_test(NAME ostf_sequence_plan_tests COMMAND ostf_sequence_plan_tests)

add_executable(ostf_analyzer_meter_tests tests/analyzer_meter_tests.cpp)
target_include_directories(ostf_analyzer_meter_tests PRIVATE src/plugins/effects)
add_test(NAME ostf_analyzer_meter_tests COMMAND ostf_analyzer_meter_tests)

if (OSTF_STUDIO_BUILD_GUI)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.5
        GIT_SHALLOW TRUE
        UPDATE_DISCONNECTED TRUE
    )
    FetchContent_MakeAvailable(JUCE)
    if(EXISTS "${juce_SOURCE_DIR}/.git")
        find_package(Git REQUIRED)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${juce_SOURCE_DIR}" rev-parse HEAD
            OUTPUT_VARIABLE juce_revision OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        if(NOT juce_revision STREQUAL "d60b7a78030661574a615b586d9325ba7a7fa7dd")
            message(FATAL_ERROR "JUCE checkout does not match the pinned 9.0.5 revision: ${juce_revision}")
        endif()
    endif()

    set(JSONCONS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(OSTF_DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/downloads" CACHE PATH "Verified dependency archives")
    FetchContent_Declare(jsoncons
        DOWNLOAD_DIR "${OSTF_DOWNLOAD_DIR}/jsoncons-v1.5.0"
        URL https://codeload.github.com/danielaparker/jsoncons/zip/refs/tags/v1.5.0
        URL_HASH SHA256=6de746d3fd381937c9fc58ed47df7404792881b9ba924d43124dc6fb7c22f741)
    FetchContent_MakeAvailable(jsoncons)
    if(APPLE)
        # Each VST3 owns its JUCE objects, including the immortal empty String.
        # Apply the wrapper's visibility to the static libraries that supply its modules too.
        set(CMAKE_C_VISIBILITY_PRESET hidden)
        set(CMAKE_CXX_VISIBILITY_PRESET hidden)
        set(CMAKE_OBJCXX_VISIBILITY_PRESET hidden)
        set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
        foreach(entry GetPluginFactory bundleEntry bundleExit)
            add_link_options("$<$<STREQUAL:$<TARGET_PROPERTY:JUCE_TARGET_KIND_STRING>,VST3>:LINKER:-exported_symbol,_${entry}>")
        endforeach()
    endif()
    set(score_schemas)
    foreach(version 3.5.0 4.0.0 4.1.0 4.2.0 4.3.0 5.0.0 5.1.0 package-manifest-1.1 production-session-0.4
            5.2.0 package-manifest-1.2 production-session-0.5 common-1.0 special-tracks-1.0 notation-1.0 musical-model-1.0 interchange-1.0 audio-model-1.0)
        list(APPEND score_schemas "third_party/ostf-schemas/ostf-${version}.schema.json")
    endforeach()
    juce_add_binary_data(OSTFScoreSchemas HEADER_NAME ScoreSchemas.h NAMESPACE ScoreSchemas SOURCES ${score_schemas})
    add_library(ostf_score_validation STATIC src/core/ScoreSchema.cpp)
    target_link_libraries(ostf_score_validation PRIVATE jsoncons OSTFScoreSchemas)
    if(MSVC)
        target_compile_options(ostf_score_validation PRIVATE /bigobj)
    endif()

    set(effect_catalog "${CMAKE_CURRENT_SOURCE_DIR}/src/plugins/effects/catalog.json")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${effect_catalog}")
    file(READ "${effect_catalog}" effects)
    string(JSON effect_count LENGTH "${effects}")
    math(EXPR last_effect "${effect_count}-1")
    # Share the JUCE module objects across the stock effect wrappers.
    add_library(ostf_effect_dsp STATIC src/plugins/effects/StudioEffect.cpp src/plugins/effects/MixingEffects.cpp src/plugins/instruments/StudioInstrument.cpp)
    set_target_properties(ostf_effect_dsp PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_compile_definitions(ostf_effect_dsp PUBLIC JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(ostf_effect_dsp PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_recommended_config_flags)
    target_include_directories(ostf_effect_dsp INTERFACE "$<TARGET_PROPERTY:juce::juce_core,INTERFACE_JUCE_MODULE_PATH>")

    set(ostf_vst_sdk "${JUCE_MODULES_DIR}/juce_audio_processors_headless/format_types/VST3_SDK")
    add_library(ostf_scale_document STATIC src/plugins/scale/ScaleDocument.cpp
                "${JUCE_MODULES_DIR}/juce_cryptography/juce_cryptography.cpp")
    set_target_properties(ostf_scale_document PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_link_libraries(ostf_scale_document PRIVATE jsoncons ostf_score_validation ostf_effect_dsp)
    juce_add_plugin(OSTFGMSoundModule
        COMPANY_NAME "OSTF Studio"
        BUNDLE_ID "org.ostf.gmsoundmodule"
        PLUGIN_MANUFACTURER_CODE Ostf
        PLUGIN_CODE Ogm1
        PRODUCT_NAME "OSTF GM Sound Module" PLUGIN_NAME "GM Sound Module"
        FORMATS VST3
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        VST3_CATEGORIES Instrument Synth
    )
    target_sources(OSTFGMSoundModule PRIVATE src/plugins/GMSoundModule.cpp)
    target_include_directories(OSTFGMSoundModule PRIVATE third_party/tinysoundfont)
    target_compile_definitions(OSTFGMSoundModule PRIVATE JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_CURL=0)
    juce_add_binary_data(OSTFGMPreviewBank HEADER_NAME GMPreviewData.h NAMESPACE GMPreviewData SOURCES assets/StudioPreview.sf2)
    target_link_libraries(OSTFGMSoundModule PRIVATE OSTFGMPreviewBank juce::juce_audio_processors juce::juce_recommended_config_flags)
    set(OSTF_FLUID_R3_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build-tools/fluid-r3")
    file(GLOB fluid_payload CONFIGURE_DEPENDS "${OSTF_FLUID_R3_DIR}/FluidR3_GM.sf2" "${OSTF_FLUID_R3_DIR}/FluidR3-License.txt")
    list(LENGTH fluid_payload fluid_file_count)
    if(fluid_file_count EQUAL 2)
        set_property(TARGET OSTFGMSoundModule_VST3 APPEND PROPERTY LINK_DEPENDS "${fluid_payload}")
        add_custom_command(TARGET OSTFGMSoundModule_VST3 POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../Resources"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${OSTF_FLUID_R3_DIR}/FluidR3_GM.sf2" "${OSTF_FLUID_R3_DIR}/FluidR3-License.txt"
                "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../Resources")
    else()
        add_custom_command(TARGET OSTFGMSoundModule_VST3 POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E rm -f
                "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../Resources/FluidR3_GM.sf2"
                "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../Resources/FluidR3-License.txt")
    endif()

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/DocumentTypes.plist")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/assets/DocumentTypes.plist" ostf_document_types)
    if(MSVC)
        set_property(SOURCE src/ui/NewProjectGenerator.cpp src/ui/SequenceTool.cpp src/plugins/scale/ScaleEditor.cpp tests/track_view_smoke.cpp tests/notation_smoke.cpp tests/ostfp_preview_tests.cpp
                     APPEND PROPERTY COMPILE_OPTIONS /utf-8)
    endif()
    if(WIN32 AND NOT JUCE_WEBVIEW2_PACKAGE_LOCATION)
        FetchContent_Declare(ostf_webview2
            URL https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3485.44/microsoft.web.webview2.1.0.3485.44.nupkg
            URL_HASH SHA256=bc09150b179246ac90189649b13be8e6b11b3ac200e817e18df106e1f3cf489e
            SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/Microsoft.Web.WebView2-1.0.3485.44")
        FetchContent_MakeAvailable(ostf_webview2)
        get_filename_component(JUCE_WEBVIEW2_PACKAGE_LOCATION "${ostf_webview2_SOURCE_DIR}" DIRECTORY)
    endif()
    juce_add_gui_app(OSTFStudio
        PRODUCT_NAME "OSTF Studio"
        COMPANY_NAME "OSTF"
        BUNDLE_ID "org.ostf.studio"
        NEEDS_WEBVIEW2 TRUE NEEDS_WEB_BROWSER TRUE
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "OSTF Studio uses the selected audio input to record audio clips and display input levels."
        ICON_BIG "assets/AppIcon.png"
        PLIST_TO_MERGE "${ostf_document_types}"
    )
    if (APPLE)
        set(ostf_document_icons assets/OstfScore.icns assets/OstfpPackage.icns)
        target_sources(OSTFStudio PRIVATE ${ostf_document_icons})
        set_source_files_properties(${ostf_document_icons} PROPERTIES MACOSX_PACKAGE_LOCATION Resources HEADER_FILE_ONLY TRUE)
    endif()
    juce_add_binary_data(OSTFEnglishLexicon HEADER_NAME EnglishLexiconData.h NAMESPACE EnglishLexiconData SOURCES assets/voices/english-lexicon.gz)

    juce_add_binary_data(OSTFStudioAssets SOURCES
        assets/AppIcon.png assets/Japanese.txt assets/NewProject.ostf assets/GMFamilies.json
        examples/demo-songs/neon-platforms.ostfp examples/demo-songs/blue-hour-waltz.ostfp
        examples/demo-songs/blue-hour-waltz-shared-gm.ostfp examples/demo-songs/four-notes-pitch-study.ostfp
        examples/demo-songs/relay-circuit.ostfp examples/demo-songs/paper-lantern-replies.ostfp
        examples/demo-songs/offset-bridges.ostfp examples/demo-songs/copper-mile.ostfp examples/demo-songs/first-light-vector.ostfp)
    juce_add_plugin(OSTFStudioPlugin COMPANY_NAME "OSTF Studio" BUNDLE_ID org.ostf.studio.plugin
        PLUGIN_MANUFACTURER_CODE Ostf PLUGIN_CODE Osd1 PRODUCT_NAME "OSTF Studio"
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_WEBVIEW2 TRUE NEEDS_WEB_BROWSER TRUE FORMATS VST3 VST3_CATEGORIES Instrument
        VST3_COPY_DIR "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>" COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(OSTFStudioPlugin PRIVATE src/plugins/studio/StudioProcessor.cpp)
    target_compile_definitions(OSTFStudioPlugin PRIVATE OSTF_STUDIO_HOSTED=1)
    target_sources(OSTFStudio PRIVATE src/app/Main.cpp tests/stock_effects_smoke.cpp tests/track_view_smoke.cpp tests/sdk_timeline_smoke.cpp
        tests/notation_smoke.cpp tests/transport_smoke.cpp tests/piano_edit_smoke.cpp tests/theory_guide_smoke.cpp)
    set_property(SOURCE src/ui/PluginBrowser.cpp APPEND PROPERTY INCLUDE_DIRECTORIES
        "$<TARGET_PROPERTY:jsoncons,INTERFACE_INCLUDE_DIRECTORIES>")
    set_property(SOURCE src/ui/MainComponent.cpp src/ui/TrackTools.cpp src/ui/MotifTool.cpp src/ui/SequenceTool.cpp src/ui/SectionToolEdits.cpp tests/stock_effects_smoke.cpp tests/track_view_smoke.cpp APPEND PROPERTY INCLUDE_DIRECTORIES "${ostf_vst_sdk}")
    if (WIN32)
        target_compile_definitions(OSTFStudio PRIVATE JUCE_ASIO=$<BOOL:${OSTF_STUDIO_ENABLE_ASIO}>)
    elseif (APPLE)
        enable_language(OBJCXX)
    endif()
    # The provider only uses JUCE core types. Each final binary supplies its own JUCE implementation.
    add_library(ostf_analysis_provider STATIC src/ui/AnalysisService.cpp)
    set_target_properties(ostf_analysis_provider PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_include_directories(ostf_analysis_provider PRIVATE src "${JUCE_MODULES_DIR}")
    target_compile_definitions(ostf_analysis_provider PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_USE_CURL=0
        "$<$<CONFIG:Debug>:DEBUG=1;_DEBUG=1>")
    target_link_libraries(ostf_analysis_provider PRIVATE juce::juce_recommended_config_flags)

    set(ostf_sdk_dir "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ostf-sdk")
    juce_add_binary_data(OSTFToolSdkData HEADER_NAME ToolSdkData.h NAMESPACE ToolSdkData
        SOURCES "${ostf_sdk_dir}/tool-proposals.js" "${ostf_sdk_dir}/score-metadata.js")
    juce_add_binary_data(OSTFWriterSdkData HEADER_NAME WriterSdkData.h NAMESPACE WriterSdkData
        SOURCES "${ostf_sdk_dir}/writer-sdk.zip" src/ui/sdk_writer.py src/ui/sdk_conversion.py)
    if(MSVC)
        set_property(SOURCE src/ui/TheoryGuide.cpp APPEND PROPERTY COMPILE_OPTIONS /utf-8)
    endif()
    add_library(ostf_sdk_reader STATIC src/ui/SdkConversion.cpp src/ui/SdkScoreOverview.cpp src/ui/SdkClipCopy.cpp src/ui/SdkTimelineView.cpp src/ui/SdkEntryMidi.cpp src/ui/SdkExchangeView.cpp src/ui/SdkProviderView.cpp
        src/ui/SdkPerformanceTools.cpp src/ui/SdkPcmEvidence.cpp src/ui/SdkToolProposals.cpp "${JUCE_MODULES_DIR}/juce_javascript/juce_javascript.cpp"
        ${ostf_sdk_dir}/src/ostfp_deflate_zlib.cpp ${ostf_sdk_dir}/src/ostfp_manifest_json.cpp
        ${ostf_sdk_dir}/src/ostfp_manifest_members.cpp ${ostf_sdk_dir}/src/ostfp_member_identity.cpp
        ${ostf_sdk_dir}/src/ostfp_read_only.cpp ${ostf_sdk_dir}/src/ostfp_stored_zip.cpp
        ${ostf_sdk_dir}/src/ostfp_unicode15.cpp)
    set_target_properties(ostf_sdk_reader PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_include_directories(ostf_sdk_reader PRIVATE src "${ostf_sdk_dir}/include" "${ostf_sdk_dir}/examples"
        "${JUCE_MODULES_DIR}" "${JUCE_MODULES_DIR}/juce_core/zip/zlib")
    target_compile_definitions(ostf_sdk_reader PRIVATE ZLIB_CONST=1 JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
        JUCE_USE_CURL=0 "$<$<CONFIG:Debug>:DEBUG=1;_DEBUG=1>")
    add_library(ostf_sdk_stretch MODULE "${ostf_sdk_dir}/src/clip_stretch.cpp")
    target_include_directories(ostf_sdk_stretch PRIVATE third_party/signalsmith)
    target_compile_features(ostf_sdk_stretch PRIVATE cxx_std_20)
    set_target_properties(ostf_sdk_stretch PROPERTIES PREFIX "" OUTPUT_NAME "_stretch_v1"
        SUFFIX "${CMAKE_SHARED_LIBRARY_SUFFIX}" CXX_VISIBILITY_PRESET hidden)
    if(MSVC)
        target_compile_options(ostf_sdk_stretch PRIVATE /utf-8)
    endif()
    # Makefile generators need a concrete output path during offline configuration.
    get_property(stretch_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(stretch_multi_config)
        set(stretch_config "$<CONFIG>")
    else()
        set(stretch_config "${CMAKE_BUILD_TYPE}")
    endif()
    set(stretch_data "${CMAKE_CURRENT_BINARY_DIR}/generated/${stretch_config}/SdkStretchData.cpp")
    add_custom_command(OUTPUT "${stretch_data}"
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=$<TARGET_FILE:ostf_sdk_stretch>" "-DOUTPUT=${stretch_data}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSdkStretch.cmake"
        DEPENDS ostf_sdk_stretch cmake/EmbedSdkStretch.cmake VERBATIM)
    target_sources(ostf_sdk_reader PRIVATE "${stretch_data}")
    set_property(SOURCE src/ui/SdkConversion.cpp APPEND PROPERTY COMPILE_DEFINITIONS
                 OSTF_STRETCH_SUFFIX="${CMAKE_SHARED_LIBRARY_SUFFIX}")
    target_link_libraries(ostf_sdk_reader PRIVATE jsoncons OSTFToolSdkData OSTFWriterSdkData OSTFScaleAdviser juce::juce_recommended_config_flags)
    if(WIN32)
        target_sources(ostf_sdk_reader PRIVATE ${ostf_sdk_dir}/src/byte_identity_win.cpp)
        target_link_libraries(ostf_sdk_reader PRIVATE bcrypt)
    endif()

    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/studio-package-version.txt"
        CONTENT "${PROJECT_VERSION}\n${OSTF_STUDIO_DISPLAY_VERSION}\n${CMAKE_OSX_ARCHITECTURES}\n")
    configure_file(cmake/StudioVersion.cpp.in generated/StudioVersion.cpp @ONLY)
    add_library(ostf_studio_version STATIC "${CMAKE_CURRENT_BINARY_DIR}/generated/StudioVersion.cpp")
    set_target_properties(ostf_studio_version PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_include_directories(ostf_studio_version PRIVATE src)
    foreach(studio_target IN ITEMS OSTFStudio OSTFStudioPlugin)
        target_sources(${studio_target} PRIVATE src/plugins/scale/ScaleEditor.cpp)
        target_include_directories(${studio_target} PRIVATE "${ostf_vst_sdk}")
        target_link_libraries(${studio_target} PRIVATE ostf_scale_document OSTFScaleAdviser juce::juce_javascript)
        juce_generate_juce_header(${studio_target})
        target_sources(${studio_target} PRIVATE src/ui/MainComponent.cpp src/ui/NewProjectGenerator.cpp src/ui/ProjectNotes.cpp src/ui/TrackTools.cpp src/ui/MotifTool.cpp src/ui/SequenceTool.cpp src/ui/SectionToolEdits.cpp src/ui/SystemUsageMeter.cpp src/ui/AudioNoteEditing.cpp src/ui/ArrangementClipEdits.cpp src/ui/ChordReview.cpp src/ui/OstfpPreview.cpp
            src/ui/DeviceSettingsWindow.cpp src/ui/MasterAnalyzer.cpp src/ui/MixerPanel.cpp src/ui/PluginBrowser.cpp src/ui/PreviewTransport.cpp
            src/ui/SongMidi.cpp src/ui/StudioLanguage.cpp src/ui/Notation.cpp src/ui/ScoreView.cpp src/ui/ScorePdfPages.cpp src/ui/MediaImport.cpp src/ui/ScoreImportData.cpp src/ui/DawProject.cpp src/ui/StemTranscription.cpp src/ui/MusicXmlImport.cpp
            src/ui/TheoryGuide.cpp src/ui/SynthVExport.cpp src/ui/AudioExport.cpp src/ui/RenderAudio.cpp)
        target_sources(${studio_target} PRIVATE src/ui/SdkPitch.cpp)
        target_include_directories(${studio_target} PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
        target_link_libraries(${studio_target} PRIVATE ostf_studio_version ostf_analysis_provider ostf_sdk_reader)
        target_compile_definitions(${studio_target} PRIVATE OSTF_STUDIO_NATIVE_SCALE=1 JUCE_WEB_BROWSER=1
            $<$<PLATFORM_ID:Windows>:JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1>
            JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=$<BOOL:${APPLE}> JUCE_VST3_CAN_REPLACE_VST2=0)
        target_link_libraries(${studio_target} PRIVATE
            OSTFEnglishLexicon
            ostf_studio_core
            ostf_score_validation
            OSTFStudioAssets
            juce::juce_gui_extra
            juce::juce_dsp
            juce::juce_audio_utils
            juce::juce_cryptography
            juce::juce_recommended_config_flags
        )
        if (WIN32)
            target_sources(${studio_target} PRIVATE src/ui/NativePrint.cpp)
            target_link_libraries(${studio_target} PRIVATE comdlg32 gdi32 mf mfplat mfreadwrite mfuuid)
        elseif (APPLE)
            set_target_properties(${studio_target} PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
            target_sources(${studio_target} PRIVATE src/ui/NativePrint.mm)
            set_source_files_properties(src/ui/NativePrint.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
            target_link_libraries(${studio_target} PRIVATE "-framework PDFKit")
        endif()
        if (WIN32 AND MSVC)
            target_link_libraries(${studio_target} PRIVATE windowsapp shcore shlwapi windowscodecs)
        elseif (APPLE)
            target_link_libraries(${studio_target} PRIVATE "-framework CoreGraphics" "-framework ImageIO")
        endif()
    endforeach()
    include(packaging/collect-notices.cmake)
    ostf_attach_notices(OSTFStudioPlugin_VST3)
    juce_enable_copy_plugin_step(OSTFStudioPlugin)
    add_executable(ostf_hosted_studio_tests tests/hosted_studio.cpp)
    if (APPLE)
        set_source_files_properties(tests/hosted_studio.cpp PROPERTIES LANGUAGE OBJCXX)
        set_target_properties(ostf_hosted_studio_tests PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
    endif()
    target_compile_definitions(ostf_hosted_studio_tests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_PLUGINHOST_VST3=1)
    target_include_directories(ostf_hosted_studio_tests PRIVATE "${JUCE_MODULES_DIR}")
    target_link_libraries(ostf_hosted_studio_tests PRIVATE OSTFStudioPlugin juce::juce_recommended_config_flags)
    add_dependencies(ostf_hosted_studio_tests OSTFStudioPlugin_VST3)
    add_test(NAME ostf_studio_external_host COMMAND ostf_hosted_studio_tests
        "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>/OSTF Studio.vst3"
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostfp")
    set_tests_properties(ostf_studio_external_host PROPERTIES TIMEOUT 90 RUN_SERIAL TRUE)
    juce_add_binary_data(OSTFToolAppearance HEADER_NAME ToolAppearanceData.h NAMESPACE ToolAppearanceData
        SOURCES src/plugins/tools/ToolControls.css)
    add_subdirectory(src/plugins/scale)
    add_subdirectory(src/plugins/rack)
    add_subdirectory(src/plugins/effects)
    juce_add_binary_data(OSTFScaleGuideData HEADER_NAME ScaleGuideData.h NAMESPACE ScaleGuideData
        SOURCES src/plugins/tools/scale-guide/ScaleGuide.html
                src/plugins/tools/caged-guide/CagedGuide.html
                src/plugins/tools/chord-voicing-guide/ChordVoicingGuide.html
                src/plugins/tools/chord-voicing-guide/VoicingEngine.js)
    set(ostf_native_tool_sources src/plugins/tools/NoteSplit.cpp src/plugins/tools/GuitarVoicer.cpp
        src/plugins/tools/MotifExpander.cpp src/plugins/tools/SequenceGenerator.cpp src/plugins/tools/PracticeDrummer.cpp src/plugins/tools/ScaleGuide.cpp src/plugins/tools/MidiPatternTool.cpp
        src/plugins/tools/VelocityRange.cpp src/plugins/tools/VelocityShaper.cpp)
    set_source_files_properties(${ostf_native_tool_sources} PROPERTIES
        COMPILE_DEFINITIONS OSTF_NATIVE_TOOL=1 COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
    foreach(studio_target IN ITEMS OSTFStudio OSTFStudioPlugin)
        target_sources(${studio_target} PRIVATE ${ostf_native_tool_sources})
        target_sources(${studio_target} PRIVATE src/ui/GeneratorAudition.cpp)
        target_include_directories(${studio_target} PRIVATE third_party/tinysoundfont)
        target_link_libraries(${studio_target} PRIVATE OSTFGMPreviewBank)
        target_link_libraries(${studio_target} PRIVATE PracticeGroovesData OSTFScaleGuideData OSTFToolAppearance)
    endforeach()
    set(generator_package "Tools/org.ostf.new-project-generator/3.2.0")
    add_library(OSTFNewProjectGenerator MODULE src/plugins/tools/project-generator/Module.cpp)
    set_target_properties(OSTFNewProjectGenerator PROPERTIES
        PREFIX "" OUTPUT_NAME "New Project Generator"
        CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/StudioTools/$<CONFIG>/${generator_package}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/StudioTools/$<CONFIG>/${generator_package}")
    target_compile_definitions(OSTFNewProjectGenerator PRIVATE JUCE_USE_CURL=0)
    target_link_libraries(OSTFNewProjectGenerator PRIVATE juce::juce_core juce::juce_recommended_config_flags)
    if(MSVC)
        target_compile_options(OSTFNewProjectGenerator PRIVATE /utf-8)
    endif()
    if(APPLE)
        set(generator_preview "${CMAKE_BINARY_DIR}/OSTFStudio_artefacts/$<CONFIG>/${generator_package}")
    else()
        set(generator_preview "$<TARGET_FILE_DIR:OSTFStudio>/${generator_package}")
    endif()
    add_custom_target(OSTFStudioGeneratorPreview ALL
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${generator_preview}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:OSTFNewProjectGenerator>" "${generator_preview}"
        DEPENDS OSTFStudio OSTFNewProjectGenerator VERBATIM)
    add_custom_target(OSTFStudioWithTools DEPENDS OSTFStudioGeneratorPreview OSTFSynthScaleEditor_VST3 ${ostf_tool_vst3_targets})
    add_dependencies(ostf_scale_instrument_tests OSTFSynthFM_VST3)
    configure_file(src/plugins/effects/StockEffects.h.in generated/StockEffects.h @ONLY)

    add_executable(ostf_gm_channel_activity_tests tests/gm_channel_activity_tests.cpp src/ui/PreviewTransport.cpp
        src/ui/OstfpPreview.cpp src/ui/SongMidi.cpp)
    target_include_directories(ostf_gm_channel_activity_tests PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(ostf_gm_channel_activity_tests PRIVATE OSTFGMSoundModule ostf_effect_dsp ostf_sdk_reader
        OSTFEnglishLexicon ostf_score_validation ostf_studio_core juce::juce_audio_devices juce::juce_audio_formats
        juce::juce_cryptography juce::juce_recommended_config_flags)
    add_test(NAME ostf_gm_channel_activity_tests COMMAND ostf_gm_channel_activity_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/neon-platforms.ostfp")

    add_executable(ostf_studio_chatgpt_tests tests/chatgpt_connection_tests.cpp)
    target_include_directories(ostf_studio_chatgpt_tests PRIVATE src)
    target_compile_definitions(ostf_studio_chatgpt_tests PRIVATE JUCE_USE_CURL=0)
    target_link_libraries(ostf_studio_chatgpt_tests PRIVATE ostf_analysis_provider juce::juce_core)
    add_test(NAME ostf_studio_chatgpt_connection COMMAND ostf_studio_chatgpt_tests)

    set_property(SOURCE src/ui/SdkPitch.cpp APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/third_party/ostf-sdk/pitch")
    if(MSVC)
        set_property(SOURCE src/ui/SdkPitch.cpp APPEND PROPERTY COMPILE_OPTIONS /fp:strict /utf-8)
    else()
        set_property(SOURCE src/ui/SdkPitch.cpp APPEND PROPERTY COMPILE_OPTIONS -fno-fast-math -ffp-contract=off)
    endif()
    add_executable(ostf_pitch_probe tests/audio_pitch_probe.cpp src/ui/SdkPitch.cpp)
    target_include_directories(ostf_pitch_probe PRIVATE third_party/signalsmith)
    target_compile_definitions(ostf_pitch_probe PRIVATE JUCE_USE_CURL=0)
    target_link_libraries(ostf_pitch_probe PRIVATE juce::juce_audio_formats)
    add_test(NAME ostf_audio_pitch_render COMMAND ostf_pitch_probe --self-test)
    if(Python3_Interpreter_FOUND)
        add_test(NAME ostf_sdk_clip_stretch COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/sdk_clip_stretch.py" "$<TARGET_FILE:ostf_sdk_stretch>")
        add_test(NAME ostf_sdk_conversion COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_conversion.py")
        add_test(NAME ostf_sdk_pitch_copy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_pitch.py" "$<TARGET_FILE:ostf_pitch_probe>")
    endif()

    add_executable(ostf_studio_ostfp_tests tests/ostfp_preview_tests.cpp tests/synthv_export_tests.cpp tests/dawproject_tests.cpp src/ui/DawProject.cpp src/ui/ScoreImportData.cpp src/ui/OstfpPreview.cpp src/ui/SongMidi.cpp src/ui/SynthVExport.cpp)
    target_include_directories(ostf_studio_ostfp_tests PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated" "${ostf_sdk_dir}/include")
    target_compile_definitions(ostf_studio_ostfp_tests PRIVATE JUCE_USE_CURL=0)
    target_link_libraries(ostf_studio_ostfp_tests PRIVATE ostf_studio_version ostf_studio_core ostf_score_validation ostf_sdk_reader juce::juce_cryptography juce::juce_audio_formats)
    add_test(NAME ostf_studio_ostfp_tests COMMAND ostf_studio_ostfp_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/10-comprehensive-core.ostfp")
    add_test(NAME ostf_studio_52 COMMAND ostf_studio_ostfp_tests --ostf52 "${CMAKE_SOURCE_DIR}/tests/fixtures/ostf52")
    add_test(NAME ostf_studio_sdk_overview COMMAND ostf_studio_ostfp_tests --sdk-overview "${CMAKE_SOURCE_DIR}")
    if(Python3_Interpreter_FOUND AND Python3_VERSION VERSION_GREATER_EQUAL "3.11")
        add_test(NAME ostf_studio_sdk_open_project COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_open_project.py")
        add_test(NAME ostf_studio_sdk_writer COMMAND ostf_studio_ostfp_tests --sdk-writer "${CMAKE_SOURCE_DIR}" "${Python3_EXECUTABLE}")
        add_test(NAME ostf_studio_sdk_performance_tools COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_performance_tools.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_pcm_evidence COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_pcm_evidence.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_subtitles COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_subtitles.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_lite COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_lite.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_lite_window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_lite_window.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_interchange_original COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_interchange_original.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_core_window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_core_window.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_visit_window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_core_window.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>" --visits)
        add_test(NAME ostf_studio_sdk_duration COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_duration.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_generation_job COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_generation_job.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_provider COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_provider.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_arrangement_copy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_arrangement_copy.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_musicxml_copy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_musicxml_copy.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_phrase_copy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_phrase_copy.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_audio_note_copy COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_audio_note_copy.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_package_readiness COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_package_readiness.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_history COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_project_history.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_exchange COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_exchange.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_proposals COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_proposal_exchange.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
        add_test(NAME ostf_studio_sdk_entry_midi COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/sdk_midi_entry.py"
            "$<TARGET_FILE:ostf_studio_ostfp_tests>")
    endif()
    add_test(NAME ostf_dawproject_exchange COMMAND ostf_studio_ostfp_tests --dawproject "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/dawproject-test-output")
    add_test(NAME ostf_studio_synthv_export COMMAND ostf_studio_ostfp_tests --svp "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/svp-test-output")
    foreach(version 3.5.0 4.0.0 4.1.0 4.2.0 4.3.0)
        add_test(NAME ostf_studio_read_${version} COMMAND ostf_studio_ostfp_tests --legacy
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/legacy/${version}.ostf")
    endforeach()
    add_test(NAME ostf_studio_demo_gallery COMMAND ostf_studio_ostfp_tests --gallery
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs")
    add_test(NAME ostf_studio_song_midi COMMAND ostf_studio_ostfp_tests --smf
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostf")
    add_test(NAME ostf_studio_languages COMMAND ostf_studio_ostfp_tests --languages
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/Japanese.txt")
    if(WIN32 AND OSTF_STUDIO_ENABLE_ASIO)
        add_test(NAME ostf_studio_asio_backend COMMAND OSTFStudio --asio-backend-smoke)
        set_tests_properties(ostf_studio_asio_backend PROPERTIES TIMEOUT 15)
    endif()
    if (WIN32 OR APPLE)
        add_test(NAME ostf_studio_startup COMMAND OSTFStudio --startup-smoke)
        add_test(NAME ostf_studio_sdk_timeline COMMAND OSTFStudio --sdk-timeline-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sdk/02-expanded-song.ostf")
        set_tests_properties(ostf_studio_sdk_timeline PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
        if(Python3_Interpreter_FOUND AND Python3_VERSION VERSION_GREATER_EQUAL "3.11")
            add_test(NAME ostf_studio_sdk_lite_window_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/score-interchange/across-the-bar.ostfl.json")
            add_test(NAME ostf_studio_sdk_core_window_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/score-interchange/two-takes-one-chorus.ostf" --core-note-window)
            add_test(NAME ostf_studio_sdk_duration_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/score-interchange/two-tempos.ostf" --duration-offer)
            add_test(NAME ostf_studio_sdk_provider_ui COMMAND OSTFStudio --sdk-provider-smoke "${CMAKE_SOURCE_DIR}")
            add_test(NAME ostf_studio_sdk_external_asset_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_SOURCE_DIR}/examples/score-interchange/external-reference.ostfp" --external-asset)
            add_test(NAME ostf_studio_sdk_dsp_fallback_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_SOURCE_DIR}/tests/fixtures/sdk/05-dsp-fallback.ostfp" --dsp-fallback)
            add_test(NAME ostf_studio_sdk_session_parts_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_SOURCE_DIR}/examples/score-interchange/band-rehearsal.ostfp" --session-parts)
            add_test(NAME ostf_studio_sdk_visit_window_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_SOURCE_DIR}/examples/score-interchange/repeated-chorus.ostf" --visit-note-window)
            add_test(NAME ostf_studio_sdk_visit_parts_ui COMMAND OSTFStudio --sdk-timeline-smoke
                "${CMAKE_SOURCE_DIR}/examples/score-interchange/rest-on-repeat.ostf" --visit-part-window)
            set_tests_properties(ostf_studio_sdk_lite_window_ui ostf_studio_sdk_core_window_ui ostf_studio_sdk_duration_ui ostf_studio_sdk_provider_ui ostf_studio_sdk_external_asset_ui ostf_studio_sdk_dsp_fallback_ui ostf_studio_sdk_session_parts_ui ostf_studio_sdk_visit_window_ui ostf_studio_sdk_visit_parts_ui PROPERTIES TIMEOUT 120 RUN_SERIAL TRUE
                ENVIRONMENT "OSTF_SDK_PYTHON=${Python3_EXECUTABLE}")
            # Only the score is a launch document. The offer belongs to the comparison dialog.
            set_property(TEST ostf_studio_sdk_duration_ui APPEND PROPERTY ENVIRONMENT
                "OSTF_TEST_DURATION_OFFER=${CMAKE_CURRENT_SOURCE_DIR}/examples/score-interchange/720ms.offer.json")
        endif()
        add_test(NAME ostf_studio_open_sdk_candidate COMMAND OSTFStudio --startup-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sdk/portable-dsp.candidate.ostfp")
        set_tests_properties(ostf_studio_open_sdk_candidate PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
        add_test(NAME ostf_studio_transport COMMAND OSTFStudio --transport-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/10-comprehensive-core.ostfp" "${CMAKE_CURRENT_BINARY_DIR}/transport-check")
        set_tests_properties(ostf_studio_transport PROPERTIES TIMEOUT 90)
        add_test(NAME ostf_studio_notation COMMAND OSTFStudio --notation-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostfp" "${CMAKE_CURRENT_BINARY_DIR}/notation-check")
        add_test(NAME ostf_studio_written_notation COMMAND OSTFStudio --notation-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/ostf52/11-notation-piano-tie-grace.ostf" "${CMAKE_CURRENT_BINARY_DIR}/notation-52-check")
        set_tests_properties(ostf_studio_notation ostf_studio_written_notation PROPERTIES TIMEOUT 120)
        add_test(NAME ostf_native_comps COMMAND OSTFStudio --native-comp-smoke "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/26-midi-comp.ostf")
        add_test(NAME ostf_studio_cc_demo COMMAND OSTFStudio --live-session-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/blue-hour-waltz-shared-gm.ostfp")
        add_test(NAME ostf_studio_pitch_demo COMMAND OSTFStudio --live-session-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/four-notes-pitch-study.ostfp")
        add_test(NAME ostf_studio_project_generator COMMAND OSTFStudio --project-generator-smoke)
        add_test(NAME ostf_studio_guitar_takes COMMAND OSTFStudio --live-session-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/copper-mile.ostf")
        add_test(NAME ostf_studio_live_session COMMAND OSTFStudio --live-session-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostf")
        add_test(NAME ostf_studio_track_view COMMAND OSTFStudio --track-view-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/10-comprehensive-core.ostfp")
        set_tests_properties(ostf_studio_track_view PROPERTIES TIMEOUT 120)
        add_test(NAME ostf_studio_vocal_piano COMMAND OSTFStudio --vocal-piano-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostfp")
        set_tests_properties(ostf_studio_vocal_piano PROPERTIES TIMEOUT 120)
        add_test(NAME ostf_studio_piano_edits COMMAND OSTFStudio --piano-edit-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/10-comprehensive-core.ostfp")
        set_tests_properties(ostf_studio_piano_edits PROPERTIES TIMEOUT 60)
        add_test(NAME ostf_studio_theory_guide COMMAND OSTFStudio --theory-guide-smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/neon-platforms.ostf")
        set_tests_properties(ostf_studio_theory_guide PROPERTIES TIMEOUT 60)
        add_test(NAME ostf_studio_open_project
            COMMAND OSTFStudio --startup-smoke "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/10-comprehensive-core.ostfp")
        add_test(NAME ostf_studio_open_score
            COMMAND OSTFStudio --startup-smoke "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/paper-lantern-replies.ostf")
        set_tests_properties(ostf_studio_open_project ostf_studio_open_score PROPERTIES TIMEOUT 15)
        set_tests_properties(ostf_studio_startup PROPERTIES TIMEOUT 15)
        add_test(NAME ostf_studio_gm_plugin
            COMMAND OSTFStudio --gm-plugin-smoke
            "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../.."
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/tinysoundfont-saw.sf2")
        set_tests_properties(ostf_studio_gm_plugin PROPERTIES TIMEOUT 45)
        add_test(NAME ostf_studio_flagship_browser COMMAND OSTFStudio --flagship-browser-smoke)
        set_tests_properties(ostf_studio_flagship_browser PROPERTIES TIMEOUT 120)
        add_test(NAME ostf_studio_instruments COMMAND OSTFStudio --studio-instruments-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>" "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/first-light-vector.ostfp")
        set_tests_properties(ostf_studio_instruments PROPERTIES TIMEOUT 90)
        add_test(NAME ostf_studio_singer_playback COMMAND OSTFStudio --singer-playback-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>/OSTF Formant Singer.vst3"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/singer-listening/glass.ostf")
        set_tests_properties(ostf_studio_singer_playback PROPERTIES TIMEOUT 90)
        add_test(NAME ostf_studio_stock_effects COMMAND OSTFStudio --stock-effects-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>" "$<TARGET_FILE_DIR:OSTFGMSoundModule_VST3>/../.."
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-songs/blue-hour-waltz.ostfp")
        set_tests_properties(ostf_studio_stock_effects PROPERTIES TIMEOUT 90)
        add_test(NAME ostf_studio_plugin_focus COMMAND OSTFStudio --plugin-focus-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>/OSTF Harmonizer.vst3")
        set_tests_properties(ostf_studio_plugin_focus PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
        add_test(NAME ostf_scale_host_resize COMMAND OSTFStudio --plugin-focus-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>/OSTF Scale Editor.vst3")
        set_tests_properties(ostf_scale_host_resize PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
        if(Python3_Interpreter_FOUND AND Python3_VERSION VERSION_GREATER_EQUAL "3.11")
            add_test(NAME ostf_studio_sdk_copy_tools COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/sdk_copy_tools.py" "$<TARGET_FILE:OSTFStudio>"
                "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>")
            set_tests_properties(ostf_studio_sdk_copy_tools PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE)
        endif()
        add_test(NAME ostf_studio_track_tools COMMAND OSTFStudio --plugin-focus-smoke
            "${CMAKE_BINARY_DIR}/StudioEffects/$<CONFIG>/OSTF Velocity Shaper.vst3")
        set_tests_properties(ostf_studio_track_tools PROPERTIES TIMEOUT 90 RUN_SERIAL TRUE)
    endif()
endif()
