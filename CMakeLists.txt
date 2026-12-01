cmake_minimum_required(VERSION 3.16)
project(Linear4Color VERSION 0.8.0 LANGUAGES CXX)
if(POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()
find_package(Boost REQUIRED)
add_library(l4c src/linear4color.cpp)
target_include_directories(l4c PUBLIC include ${Boost_INCLUDE_DIRS})
target_compile_features(l4c PUBLIC cxx_std_17)
add_executable(linear4color src/main.cpp)
target_link_libraries(linear4color PRIVATE l4c)
add_executable(l4c_bench src/benchmark.cpp)
target_link_libraries(l4c_bench PRIVATE l4c)
enable_testing()
add_executable(l4c_test tests/test.cpp)
target_link_libraries(l4c_test PRIVATE l4c)
add_test(NAME correctness COMMAND l4c_test)
add_executable(l4c_match src/match.cpp)
target_link_libraries(l4c_match PRIVATE l4c)
add_executable(l4c_configuration_test tests/configuration_test.cpp)
target_link_libraries(l4c_configuration_test PRIVATE l4c)
add_test(NAME configuration_match COMMAND l4c_configuration_test)
add_executable(l4c_audit src/audit.cpp)
target_link_libraries(l4c_audit PRIVATE l4c)
add_executable(l4c_disk_test tests/disk_test.cpp)
target_link_libraries(l4c_disk_test PRIVATE l4c)
add_test(NAME disk_certificate COMMAND l4c_disk_test)

add_executable(l4c_packing_test tests/packing_test.cpp)
target_link_libraries(l4c_packing_test PRIVATE l4c)
add_test(NAME configuration_packing COMMAND l4c_packing_test)

add_executable(l4c_extend src/extend.cpp)
target_link_libraries(l4c_extend PRIVATE l4c)
add_executable(l4c_extension_test tests/extension_test.cpp)
target_link_libraries(l4c_extension_test PRIVATE l4c)
add_test(NAME boundary_extension COMMAND l4c_extension_test)

add_executable(l4c_kempe src/kempe.cpp)
target_link_libraries(l4c_kempe PRIVATE l4c)
add_executable(l4c_kempe_test tests/kempe_test.cpp)
target_link_libraries(l4c_kempe_test PRIVATE l4c)
add_test(NAME exterior_kempe COMMAND l4c_kempe_test)

add_executable(l4c_sequence_test tests/sequence_test.cpp)
target_link_libraries(l4c_sequence_test PRIVATE l4c)
add_test(NAME kempe_sequence COMMAND l4c_sequence_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_abstract src/abstract.cpp)
target_link_libraries(l4c_abstract PRIVATE l4c)
add_executable(l4c_abstract_test tests/abstract_test.cpp)
target_link_libraries(l4c_abstract_test PRIVATE l4c)
add_test(NAME abstract_kempe COMMAND l4c_abstract_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_closure src/closure.cpp)
target_link_libraries(l4c_closure PRIVATE l4c)
add_executable(l4c_closure_test tests/closure_test.cpp)
target_link_libraries(l4c_closure_test PRIVATE l4c)
add_test(NAME kempe_closure COMMAND l4c_closure_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND AND UNIX)
  add_test(NAME closure_batch COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/audit_closure_test.py
    $<TARGET_FILE:l4c_closure> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

add_executable(l4c_packed_closure_test tests/packed_closure_test.cpp)
target_link_libraries(l4c_packed_closure_test PRIVATE l4c)
add_test(NAME packed_closure COMMAND l4c_packed_closure_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_closure_bench src/closure_benchmark.cpp)
target_include_directories(l4c_closure_bench PRIVATE tests)
target_link_libraries(l4c_closure_bench PRIVATE l4c)

add_executable(l4c_direct_partitions_test tests/direct_partitions_test.cpp)
target_link_libraries(l4c_direct_partitions_test PRIVATE l4c)
add_test(NAME direct_partitions COMMAND l4c_direct_partitions_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_ring12_test tests/ring12_test.cpp)
target_link_libraries(l4c_ring12_test PRIVATE l4c)
add_test(NAME ring12 COMMAND l4c_ring12_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_reduction_test tests/reduction_test.cpp)
target_link_libraries(l4c_reduction_test PRIVATE l4c)
add_test(NAME disk_recovery COMMAND l4c_reduction_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_stack_test tests/stack_test.cpp)
target_link_libraries(l4c_stack_test PRIVATE l4c)
add_test(NAME reduction_stack COMMAND l4c_stack_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_reduce src/reduce.cpp)
target_link_libraries(l4c_reduce PRIVATE l4c)
if(Python3_Interpreter_FOUND)
  add_test(NAME reduction_cli COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/reduce_cli_test.py
    $<TARGET_FILE:l4c_reduce> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

add_executable(l4c_stack_kempe_test tests/stack_kempe_test.cpp)
target_link_libraries(l4c_stack_kempe_test PRIVATE l4c)
add_test(NAME stack_kempe COMMAND l4c_stack_kempe_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_automatic_test tests/automatic_test.cpp)
target_link_libraries(l4c_automatic_test PRIVATE l4c)
add_test(NAME automatic_reduction COMMAND l4c_automatic_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

add_executable(l4c_auto src/auto.cpp)
target_link_libraries(l4c_auto PRIVATE l4c)
if(Python3_Interpreter_FOUND)
  add_test(NAME automatic_cli COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/auto_cli_test.py
    $<TARGET_FILE:l4c_auto> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

add_executable(l4c_catalog_test tests/catalog_test.cpp)
target_link_libraries(l4c_catalog_test PRIVATE l4c)
add_test(NAME certified_catalog COMMAND l4c_catalog_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

if(Python3_Interpreter_FOUND)
  add_test(NAME catalog_cli COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_cli_test.py
    $<TARGET_FILE:l4c_auto> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

add_executable(l4c_control_test tests/control_test.cpp)
target_link_libraries(l4c_control_test PRIVATE l4c)
add_test(NAME resource_control COMMAND l4c_control_test)

add_executable(l4c_automatic_control_test tests/automatic_control_test.cpp)
target_link_libraries(l4c_automatic_control_test PRIVATE l4c)
add_test(NAME automatic_control COMMAND l4c_automatic_control_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

if(Python3_Interpreter_FOUND)
  add_test(NAME controlled_cli COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/controlled_cli_test.py
    $<TARGET_FILE:l4c_auto> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

add_executable(l4c_pairings_test tests/pairings_test.cpp)
target_link_libraries(l4c_pairings_test PRIVATE l4c)
add_test(NAME planar_pairings COMMAND l4c_pairings_test)

add_executable(l4c_pairing_targets_test tests/pairing_targets_test.cpp)
target_link_libraries(l4c_pairing_targets_test PRIVATE l4c)
add_test(NAME pairing_targets COMMAND l4c_pairing_targets_test)

add_executable(l4c_consistency_test tests/consistency_test.cpp)
target_link_libraries(l4c_consistency_test PRIVATE l4c)
add_test(NAME consistency_fixed_point COMMAND l4c_consistency_test)

add_executable(l4c_configuration_consistency_test tests/configuration_consistency_test.cpp)
target_link_libraries(l4c_configuration_consistency_test PRIVATE l4c)
add_test(NAME configuration_consistency COMMAND l4c_configuration_consistency_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)
add_executable(l4c_consistency src/consistency.cpp)
target_link_libraries(l4c_consistency PRIVATE l4c)

add_executable(l4c_consistency_certificate_test tests/consistency_certificate_test.cpp)
target_link_libraries(l4c_consistency_certificate_test PRIVATE l4c)
add_test(NAME consistency_certificate COMMAND l4c_consistency_certificate_test ${CMAKE_CURRENT_SOURCE_DIR}/examples)

if(Python3_Interpreter_FOUND)
  add_test(NAME consistency_cli COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/consistency_cli_test.py
    $<TARGET_FILE:l4c_consistency> ${CMAKE_CURRENT_SOURCE_DIR}/examples)
endif()

if(Python3_Interpreter_FOUND)
  add_test(NAME comparison_batch COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/batch_compare_test.py)
endif()
