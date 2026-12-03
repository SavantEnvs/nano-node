# MAYHEM_MODE=fuzz: libFuzzer harnesses + -standalone reproducers (sanitizer flags come in via CMAKE_*_FLAGS).
# MAYHEM_MODE=test: upstream's own core_test/numbers.cpp gtest suite, built with normal flags.
set(MAYHEM_DIR ${CMAKE_SOURCE_DIR}/mayhem)

# Upstream's static libraries reference each other in cycles it does not declare (nano_lib uses
# secure's hardened_constants; nano_ed25519 uses crypto_lib's random_pool). Its own executables link
# `node`, whose long dependency list happens to repeat them; declaring the cycles lets CMake repeat
# the group for the smaller harness link lines.
target_link_libraries(nano_lib secure)
target_link_libraries(nano_ed25519 crypto_lib)

if(MAYHEM_MODE STREQUAL "fuzz")
  add_library(mayhem_standalone_main OBJECT $ENV{STANDALONE_FUZZ_MAIN})
  set_source_files_properties($ENV{STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
  add_library(mayhem_lsan_off OBJECT ${MAYHEM_LSAN_OFF})

  # Harnesses without their own LLVMFuzzerInitialize get mayhem/fuzz/logger_init.cpp's.
  set(MAYHEM_LOGGER_INIT ${MAYHEM_DIR}/fuzz/logger_init.cpp)

  function(mayhem_fuzzer name src)
    add_executable(${name} ${src} $<TARGET_OBJECTS:mayhem_lsan_off>)
    target_link_libraries(${name} PRIVATE ${ARGN})
    target_link_options(${name} PRIVATE $ENV{LIB_FUZZING_ENGINE})
    add_executable(${name}-standalone ${src} $<TARGET_OBJECTS:mayhem_lsan_off>
                                      $<TARGET_OBJECTS:mayhem_standalone_main>)
    target_link_libraries(${name}-standalone PRIVATE ${ARGN})
    set_target_properties(${name} ${name}-standalone PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
  endfunction()

  mayhem_fuzzer(fuzz_messages "${CMAKE_SOURCE_DIR}/nano/fuzzer_test/fuzz_messages.cpp;${MAYHEM_LOGGER_INIT}" nano_messages)
  mayhem_fuzzer(fuzz_bignum "${MAYHEM_DIR}/fuzz/fuzz_bignum.cpp;${MAYHEM_LOGGER_INIT}" nano_messages)
  mayhem_fuzzer(fuzz_endpoint_parsing "${MAYHEM_DIR}/fuzz/fuzz_endpoint_parsing.cpp;${MAYHEM_LOGGER_INIT}" node)
  mayhem_fuzzer(fuzz_block "${MAYHEM_DIR}/fuzz/fuzz_block.cpp;${MAYHEM_LOGGER_INIT}" nano_messages)
  mayhem_fuzzer(fuzz_block_json "${MAYHEM_DIR}/fuzz/fuzz_block_json.cpp;${MAYHEM_LOGGER_INIT}" nano_messages)
  mayhem_fuzzer(fuzz_vote "${MAYHEM_DIR}/fuzz/fuzz_vote.cpp;${MAYHEM_LOGGER_INIT}" nano_messages)
  mayhem_fuzzer(fuzz_config ${MAYHEM_DIR}/fuzz/fuzz_config.cpp node)
  mayhem_fuzzer(fuzz_telemetry_json ${MAYHEM_DIR}/fuzz/fuzz_telemetry_json.cpp nano_messages)
elseif(MAYHEM_MODE STREQUAL "test")
  add_executable(mayhem_numbers_test ${CMAKE_SOURCE_DIR}/nano/core_test/numbers.cpp)
  target_link_libraries(mayhem_numbers_test PRIVATE secure nano_lib gtest_main)
  set_target_properties(mayhem_numbers_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
endif()
