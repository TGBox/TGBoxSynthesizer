include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.7.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(PluginTests
    DspTest.cpp
    PluginProcessorTest.cpp
    RenderDemo.cpp
)

target_link_libraries(PluginTests
    PRIVATE
        ${PROJECT_NAME}
        Catch2::Catch2WithMain
        juce::juce_recommended_config_flags
)

# The plugin's shared-code target links JUCE modules privately, so expose its
# include paths and module definitions to the test executable explicitly.
target_include_directories(PluginTests
    PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},INCLUDE_DIRECTORIES>
)

target_compile_definitions(PluginTests
    PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_DEFINITIONS>
)

add_test(NAME PluginTests COMMAND PluginTests)