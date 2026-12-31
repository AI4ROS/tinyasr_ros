# Copyright (c) 2026 Miguel Ángel González Santamarta
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

cmake_minimum_required(VERSION 3.10)
project(tinyasr_vendor)

find_package(ament_cmake REQUIRED)
find_package(Threads REQUIRED)

find_program(GIT_EXECUTABLE git REQUIRED)
find_program(CARGO_EXECUTABLE cargo REQUIRED)

execute_process(
  COMMAND ${CARGO_EXECUTABLE} --version
  OUTPUT_VARIABLE TINYASR_CARGO_VERSION
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE TINYASR_CARGO_VERSION_RESULT
)
if(NOT TINYASR_CARGO_VERSION_RESULT EQUAL 0)
  message(FATAL_ERROR "Failed to run cargo --version")
endif()
if(TINYASR_CARGO_VERSION MATCHES "cargo ([0-9]+)\\.([0-9]+)")
  set(TINYASR_CARGO_MAJOR ${CMAKE_MATCH_1})
  set(TINYASR_CARGO_MINOR ${CMAKE_MATCH_2})
  if(TINYASR_CARGO_MAJOR LESS 1 OR (TINYASR_CARGO_MAJOR EQUAL 1 AND TINYASR_CARGO_MINOR LESS 85))
    message(FATAL_ERROR
      "TinyASR requires Rust 1.85 or newer for edition 2024; found ${TINYASR_CARGO_VERSION}. "
      "Install a current toolchain with rustup (stable).")
  endif()
else()
  message(FATAL_ERROR "Unable to determine cargo version from '${TINYASR_CARGO_VERSION}'")
endif()

set(TINYASR_REPOSITORY "https://github.com/dkaraush/tinyasr.git")
set(TINYASR_COMMIT "c2e03f26442ab2e4b9e14c3919a85eede2f86d84")

set(TINYASR_MANAGED_SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/tinyasr-src")

# Allow pointing at an existing tinyasr checkout (for offline builds).
set(TINYASR_SOURCE_DIR "${TINYASR_MANAGED_SOURCE_DIR}"
    CACHE PATH "Path to the tinyasr source checkout")

set(TINYASR_EXTENSIONS_PATCH
    "${CMAKE_CURRENT_SOURCE_DIR}/patches/tinyasr-extensions.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${TINYASR_EXTENSIONS_PATCH}")

if(TINYASR_SOURCE_DIR STREQUAL TINYASR_MANAGED_SOURCE_DIR)
  set(TINYASR_EXTERNAL_SOURCE FALSE)
  set(TINYASR_WORK_SOURCE_DIR "${TINYASR_MANAGED_SOURCE_DIR}")

  set(TINYASR_CHECKOUT_COMMIT "")
  if(EXISTS "${TINYASR_MANAGED_SOURCE_DIR}/src/lib.rs")
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR} rev-parse
              HEAD
      OUTPUT_VARIABLE TINYASR_CHECKOUT_COMMIT
      OUTPUT_STRIP_TRAILING_WHITESPACE
      RESULT_VARIABLE TINYASR_CHECKOUT_COMMIT_RESULT
      ERROR_QUIET
    )
    if(NOT TINYASR_CHECKOUT_COMMIT_RESULT EQUAL 0)
      set(TINYASR_CHECKOUT_COMMIT "")
    endif()
  endif()

  if(NOT EXISTS "${TINYASR_MANAGED_SOURCE_DIR}/src/lib.rs"
     OR NOT TINYASR_CHECKOUT_COMMIT STREQUAL TINYASR_COMMIT)
    # Only the CMake-managed build directory is ever removed.
    file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")

    # The upstream repository tracks ~1.3 GiB of model files next to the source.
    # A blobless, sparse clone fetches only the Rust sources and C headers.
    execute_process(
      COMMAND ${GIT_EXECUTABLE} clone --depth 1 --filter=blob:none --sparse
              ${TINYASR_REPOSITORY} ${TINYASR_MANAGED_SOURCE_DIR}
      RESULT_VARIABLE TINYASR_CLONE_RESULT
      ERROR_VARIABLE TINYASR_CLONE_ERROR
    )
    if(NOT TINYASR_CLONE_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")
      message(FATAL_ERROR "Failed to clone tinyasr: ${TINYASR_CLONE_ERROR}")
    endif()

    # Explicit cone mode ensures root files (Cargo.toml, LICENSE) are checked
    # out with older Git versions (e.g. Ubuntu 22.04 / ROS 2 Humble).
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR}
              sparse-checkout init --cone
      RESULT_VARIABLE TINYASR_SPARSE_INIT_RESULT
      ERROR_VARIABLE TINYASR_SPARSE_INIT_ERROR
    )
    if(NOT TINYASR_SPARSE_INIT_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")
      message(FATAL_ERROR
        "Failed to initialize sparse-checkout: ${TINYASR_SPARSE_INIT_ERROR}")
    endif()

    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR}
              sparse-checkout set src include
      RESULT_VARIABLE TINYASR_SPARSE_RESULT
      ERROR_VARIABLE TINYASR_SPARSE_ERROR
    )
    if(NOT TINYASR_SPARSE_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")
      message(FATAL_ERROR
        "Failed to sparse-checkout tinyasr: ${TINYASR_SPARSE_ERROR}")
    endif()

    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR} fetch
              --depth 1 origin ${TINYASR_COMMIT}
      RESULT_VARIABLE TINYASR_FETCH_RESULT
      ERROR_VARIABLE TINYASR_FETCH_ERROR
    )
    if(NOT TINYASR_FETCH_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")
      message(FATAL_ERROR
        "Failed to fetch tinyasr commit ${TINYASR_COMMIT}: ${TINYASR_FETCH_ERROR}")
    endif()

    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR} checkout
              FETCH_HEAD
      RESULT_VARIABLE TINYASR_CHECKOUT_RESULT
      ERROR_VARIABLE TINYASR_CHECKOUT_ERROR
    )
    if(NOT TINYASR_CHECKOUT_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_MANAGED_SOURCE_DIR}")
      message(FATAL_ERROR
        "Failed to checkout tinyasr commit: ${TINYASR_CHECKOUT_ERROR}")
    endif()
  endif()

  # Recover root files for checkouts created by older non-cone sparse setups.
  if(EXISTS "${TINYASR_MANAGED_SOURCE_DIR}/src/lib.rs"
     AND NOT EXISTS "${TINYASR_MANAGED_SOURCE_DIR}/Cargo.toml")
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR}
              sparse-checkout init --cone
      RESULT_VARIABLE TINYASR_SPARSE_FIX_INIT_RESULT
      ERROR_QUIET
    )
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_MANAGED_SOURCE_DIR}
              sparse-checkout set src include
      RESULT_VARIABLE TINYASR_SPARSE_FIX_RESULT
      ERROR_QUIET
    )
  endif()

  if(NOT EXISTS "${TINYASR_MANAGED_SOURCE_DIR}/Cargo.toml")
    message(FATAL_ERROR
      "tinyasr checkout is missing ${TINYASR_MANAGED_SOURCE_DIR}/Cargo.toml")
  endif()
else()
  # User-supplied checkout: never modify or delete it. Copy the Rust sources
  # and headers into a CMake-managed working directory, then patch that copy.
  set(TINYASR_EXTERNAL_SOURCE TRUE)
  set(TINYASR_WORK_SOURCE_DIR
      "${CMAKE_CURRENT_BINARY_DIR}/tinyasr-external-src")

  if(NOT IS_DIRECTORY "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR
      "TINYASR_SOURCE_DIR does not point to a directory: ${TINYASR_SOURCE_DIR}")
  endif()
  if(NOT EXISTS "${TINYASR_SOURCE_DIR}/src/lib.rs")
    message(FATAL_ERROR
      "TINYASR_SOURCE_DIR is missing src/lib.rs: ${TINYASR_SOURCE_DIR}")
  endif()
  if(NOT EXISTS "${TINYASR_SOURCE_DIR}/Cargo.toml")
    message(FATAL_ERROR
      "TINYASR_SOURCE_DIR is missing Cargo.toml: ${TINYASR_SOURCE_DIR}")
  endif()

  file(REMOVE_RECURSE "${TINYASR_WORK_SOURCE_DIR}")
  file(MAKE_DIRECTORY "${TINYASR_WORK_SOURCE_DIR}")

  foreach(_tinyasr_dir src include)
    execute_process(
      COMMAND ${CMAKE_COMMAND} -E copy_directory
              "${TINYASR_SOURCE_DIR}/${_tinyasr_dir}"
              "${TINYASR_WORK_SOURCE_DIR}/${_tinyasr_dir}"
      RESULT_VARIABLE TINYASR_COPY_RESULT
      ERROR_VARIABLE TINYASR_COPY_ERROR
    )
    if(NOT TINYASR_COPY_RESULT EQUAL 0)
      file(REMOVE_RECURSE "${TINYASR_WORK_SOURCE_DIR}")
      message(FATAL_ERROR
        "Failed to copy ${_tinyasr_dir} from TINYASR_SOURCE_DIR: ${TINYASR_COPY_ERROR}")
    endif()
  endforeach()

  foreach(_tinyasr_file Cargo.toml Cargo.lock README.md LICENSE)
    if(EXISTS "${TINYASR_SOURCE_DIR}/${_tinyasr_file}")
      file(COPY "${TINYASR_SOURCE_DIR}/${_tinyasr_file}"
           DESTINATION "${TINYASR_WORK_SOURCE_DIR}")
    endif()
  endforeach()
endif()

# Add small C API extensions: decoding confidence (mean token log-probability)
# for automatic language selection, external-VAD mode so the ROS
# silero_vad_node is the only VAD inference pass, and blank bias for short
# utterances.
execute_process(
  COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_WORK_SOURCE_DIR} apply --reverse
          --check ${TINYASR_EXTENSIONS_PATCH}
  RESULT_VARIABLE TINYASR_PATCH_APPLIED_RESULT
  OUTPUT_QUIET
  ERROR_QUIET
)
if(NOT TINYASR_PATCH_APPLIED_RESULT EQUAL 0)
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_WORK_SOURCE_DIR} apply --check
            ${TINYASR_EXTENSIONS_PATCH}
    RESULT_VARIABLE TINYASR_PATCH_CHECK_RESULT
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if(NOT TINYASR_PATCH_CHECK_RESULT EQUAL 0)
    if(TINYASR_EXTERNAL_SOURCE)
      message(FATAL_ERROR
        "The tinyasr extensions patch does not apply cleanly to TINYASR_SOURCE_DIR "
        "(${TINYASR_SOURCE_DIR}). Make sure it matches pinned commit ${TINYASR_COMMIT}.")
    else()
      message(FATAL_ERROR
        "The managed tinyasr source at ${TINYASR_MANAGED_SOURCE_DIR} has unexpected "
        "changes and the extensions patch cannot be applied. Delete that directory "
        "and reconfigure.")
    endif()
  endif()
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_WORK_SOURCE_DIR} apply
            --whitespace=nowarn ${TINYASR_EXTENSIONS_PATCH}
    RESULT_VARIABLE TINYASR_PATCH_RESULT
    ERROR_VARIABLE TINYASR_PATCH_ERROR
  )
  if(NOT TINYASR_PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR
      "Failed to apply tinyasr extensions patch: ${TINYASR_PATCH_ERROR}")
  endif()
endif()

set(CARGO_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo-target")
set(TINYASR_STATIC_LIBRARY "${CARGO_TARGET_DIR}/release/libtinyasr.a")

add_custom_target(tinyasr_build ALL
  COMMAND ${CMAKE_COMMAND} -E env CARGO_TARGET_DIR=${CARGO_TARGET_DIR}
          ${CARGO_EXECUTABLE} build --release --features c-api
  WORKING_DIRECTORY ${TINYASR_WORK_SOURCE_DIR}
  BYPRODUCTS ${TINYASR_STATIC_LIBRARY}
  COMMENT "Building tinyasr static library with Cargo"
  VERBATIM
)

install(FILES
  ${TINYASR_WORK_SOURCE_DIR}/include/tinyasr.h
  ${TINYASR_WORK_SOURCE_DIR}/include/tinylid.h
  DESTINATION include
)

install(FILES ${TINYASR_STATIC_LIBRARY} DESTINATION lib)

install(FILES ${TINYASR_WORK_SOURCE_DIR}/LICENSE
  DESTINATION share/${PROJECT_NAME}
  RENAME LICENSE
)

ament_export_include_directories(include)
ament_export_libraries(tinyasr)
ament_export_dependencies(Threads)
ament_package()
