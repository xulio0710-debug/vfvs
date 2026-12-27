cmake_minimum_required(VERSION 3.22)
project(VFCS VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Usa -DJUCE_DIR_LOCAL=ruta para una copia local; si no, se descarga JUCE 8.0.4
if(JUCE_DIR_LOCAL)
    add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                         GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(VFCS
    COMPANY_NAME "Prod Gebe"
    PRODUCT_NAME "VFCS"
    PLUGIN_MANUFACTURER_CODE Pgbe
    PLUGIN_CODE Vfcs
    FORMATS VST3
    VST3_CATEGORIES Fx)

# Archivos subidos sueltos a la raiz: colocarlos en su carpeta
foreach(item CaptureEngine=DSP StutterEngine=DSP TapeStopEngine=DSP DistortionEngine=DSP PhoneEngine=DSP
             ModulationEngine=DSP BackverbEngine=DSP Renderer=DSP AudioExporter=Export VFCSWaveform=GUI)
    string(REPLACE "=" ";" parts ${item})
    list(GET parts 0 name)
    list(GET parts 1 folder)
    foreach(ext h cpp)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${name}.${ext}")
            file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/${name}.${ext}" DESTINATION "${CMAKE_CURRENT_SOURCE_DIR}/Source/${folder}")
        endif()
    endforeach()
endforeach()

target_sources(VFCS PRIVATE
    Source/DSP/CaptureEngine.cpp Source/GUI/VFCSWaveform.cpp
    Source/PluginProcessor.cpp Source/PluginEditor.cpp
    Source/Parameters/ParameterLayout.cpp
    Source/GUI/VFCSLookAndFeel.cpp Source/GUI/VFCSComponents.cpp)

target_compile_definitions(VFCS PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VFCS
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

add_executable(VFCSTests Tests/HostTests.cpp)
target_include_directories(VFCSTests PRIVATE Source $<TARGET_PROPERTY:VFCS,INCLUDE_DIRECTORIES>)
target_compile_definitions(VFCSTests PRIVATE $<TARGET_PROPERTY:VFCS,COMPILE_DEFINITIONS>)
target_link_libraries(VFCSTests PRIVATE VFCS)

# Instalador de Windows (si hay Inno Setup, como en GitHub Actions): queda junto al VST3
if(WIN32)
    find_program(ISCC iscc PATHS "C:/Program Files (x86)/Inno Setup 6")
    if(ISCC)
        set(vst3dir "${CMAKE_BINARY_DIR}/VFCS_artefacts/Release/VST3")
        add_custom_command(TARGET VFCS_VST3 POST_BUILD
            COMMAND "${ISCC}" "/DSource=${vst3dir}/VFCS.vst3" "/O${vst3dir}" "${CMAKE_CURRENT_SOURCE_DIR}/installer.iss"
            VERBATIM)
    endif()
endif()
