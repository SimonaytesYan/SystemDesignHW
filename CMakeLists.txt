cmake_minimum_required(VERSION 3.16)
project(FizBuild LANGUAGES CXX)

add_library(fizbuild_core STATIC
    src/Assignment.cpp
    src/BuildReport.cpp
    src/FileAnalysisService.cpp
    src/FileStoringService.cpp
    src/LocalRecords.cpp
    src/Orchestrator.cpp
    src/Submission.cpp
)

target_include_directories(fizbuild_core PUBLIC lib)
target_compile_features(fizbuild_core PUBLIC cxx_std_17)
set_target_properties(fizbuild_core PROPERTIES CXX_EXTENSIONS OFF)

add_executable(fizbuild src/main.cpp src/CLI.cpp)
target_link_libraries(fizbuild PRIVATE fizbuild_core)
set_target_properties(fizbuild PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)

if(BUILD_TESTING)
    add_executable(fizbuild_unit_tests tests/UnitTests.cpp)
    add_executable(fizbuild_mock_tests tests/OrchestratorTests.cpp)
    foreach(target IN ITEMS fizbuild_unit_tests fizbuild_mock_tests)
        target_link_libraries(${target} PRIVATE fizbuild_core)
        set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    endforeach()

    function(register_fizbuild_tests target category)
        foreach(case_name IN LISTS ARGN)
            add_test(NAME "${category}.${case_name}" COMMAND ${target} "${case_name}")
            set_tests_properties("${category}.${case_name}" PROPERTIES LABELS "${category}")
        endforeach()
    endfunction()

    register_fizbuild_tests(fizbuild_unit_tests unit
        submission_builder
        report_status
    )
    register_fizbuild_tests(fizbuild_unit_tests service
        store_persistence
        store_missing_file
        store_directory_tree
        submit_directory_with_data_directory
        analyze_file_sizes
        analyze_directories
    )
    register_fizbuild_tests(fizbuild_mock_tests mock
        submit_success
        submit_store_unavailable
        submit_analyze_unavailable
        summary_matching_reports
        summary_store_unavailable
        summary_analyze_unavailable
    )
endif()
