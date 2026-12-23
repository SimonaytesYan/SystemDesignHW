cmake_minimum_required(VERSION 3.16)
project(FizBuild LANGUAGES CXX)

add_executable(fizbuild
    src/main.cpp
    src/Assignment.cpp
    src/BuildReport.cpp
    src/CLI.cpp
    src/FileAnalysisService.cpp
    src/FileStoringService.cpp
    src/LocalRecords.cpp
    src/Orchestrator.cpp
    src/Submission.cpp
)

target_include_directories(fizbuild PRIVATE lib)
target_compile_features(fizbuild PRIVATE cxx_std_17)
set_target_properties(fizbuild PROPERTIES CXX_EXTENSIONS OFF)
