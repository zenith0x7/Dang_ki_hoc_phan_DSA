cmake_minimum_required(VERSION 3.16)
project(DSA_Nhom3_CourseRegistration LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(dsa_core STATIC
    src/core/TextNormalizer.cpp
    src/core/RegistryCore.cpp
    src/core/RegistryRules.cpp
    src/core/RegistryMC1.cpp
    src/core/RegistryMC2a.cpp
    src/core/RegistryWaitlist.cpp
    src/core/RegistryYC1.cpp
    src/core/RegistryYC2.cpp
    src/core/RegistryYC4.cpp
    src/core/RegistryYC5.cpp
    src/persistence/CsvStore.cpp
)

target_include_directories(dsa_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(registration_cli
    src/cli/main.cpp
)
target_link_libraries(registration_cli PRIVATE dsa_core)

add_executable(bench_runner
    bench/bench_runner.cpp
    bench/bench_load.cpp
    bench/bench_mc1.cpp
    bench/bench_mc2a_sort.cpp
    bench/bench_waitlist.cpp
    bench/bench_trie.cpp
)
target_include_directories(bench_runner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/bench)
target_link_libraries(bench_runner PRIVATE dsa_core)

enable_testing()

function(add_dsa_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(${target_name} PRIVATE dsa_core)
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

add_dsa_test(test_hashtable_mc1_yc1 tests/test_hashtable_mc1_yc1.cpp)
add_dsa_test(test_mc2a_yc2 tests/test_mc2a_yc2.cpp)
add_dsa_test(test_mc2b_yc3 tests/test_mc2b_yc3.cpp)
add_dsa_test(test_yc4 tests/test_yc4.cpp)
add_dsa_test(test_register_yc5 tests/test_register_yc5.cpp)
add_dsa_test(test_csv tests/test_csv.cpp)

# D5: moi thanh vien mot tep test rieng; tep nao chua commit thi bo qua.
foreach(member quy vinh uyen an tu)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_d5_${member}.cpp)
        add_dsa_test(test_d5_${member} tests/test_d5_${member}.cpp)
    endif()
endforeach()
