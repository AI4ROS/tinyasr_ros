# Copyright (c) 2026 Miguel Ángel González Santamarta
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.10)
project(tinyasr_vendor)

find_package(ament_cmake REQUIRED)
find_package(Threads REQUIRED)

find_program(GIT_EXECUTABLE git REQUIRED)
find_program(CARGO_EXECUTABLE cargo REQUIRED)

set(TINYASR_REPOSITORY "https://github.com/dkaraush/tinyasr.git")
set(TINYASR_COMMIT "39021c5372df3d311c9968583c60331e03ab097b")

# Allow pointing at an existing tinyasr checkout (for offline builds).
set(TINYASR_SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/tinyasr-src"
    CACHE PATH "Path to the tinyasr source checkout")

set(TINYASR_EXTENSIONS_PATCH
    "${CMAKE_CURRENT_SOURCE_DIR}/patches/tinyasr-extensions.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${TINYASR_EXTENSIONS_PATCH}")

if(NOT EXISTS "${TINYASR_SOURCE_DIR}/src/lib.rs")
  file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")

  # The upstream repository tracks ~1.3 GiB of model files next to the source.
  # A blobless, sparse clone fetches only the Rust sources and C headers.
  execute_process(
    COMMAND ${GIT_EXECUTABLE} clone --depth 1 --filter=blob:none --sparse
            ${TINYASR_REPOSITORY} ${TINYASR_SOURCE_DIR}
    RESULT_VARIABLE TINYASR_CLONE_RESULT
    ERROR_VARIABLE TINYASR_CLONE_ERROR
  )
  if(NOT TINYASR_CLONE_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR "Failed to clone tinyasr: ${TINYASR_CLONE_ERROR}")
  endif()

  # Explicit cone mode ensures root files (Cargo.toml, LICENSE) are checked
  # out with older Git versions (e.g. Ubuntu 22.04 / ROS 2 Humble).
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} sparse-checkout init
            --cone
    RESULT_VARIABLE TINYASR_SPARSE_INIT_RESULT
    ERROR_VARIABLE TINYASR_SPARSE_INIT_ERROR
  )
  if(NOT TINYASR_SPARSE_INIT_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR "Failed to initialize sparse-checkout: ${TINYASR_SPARSE_INIT_ERROR}")
  endif()

  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} sparse-checkout set
            src include
    RESULT_VARIABLE TINYASR_SPARSE_RESULT
    ERROR_VARIABLE TINYASR_SPARSE_ERROR
  )
  if(NOT TINYASR_SPARSE_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR "Failed to sparse-checkout tinyasr: ${TINYASR_SPARSE_ERROR}")
  endif()

  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} fetch --depth 1 origin
            ${TINYASR_COMMIT}
    RESULT_VARIABLE TINYASR_FETCH_RESULT
    ERROR_VARIABLE TINYASR_FETCH_ERROR
  )
  if(NOT TINYASR_FETCH_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR "Failed to fetch tinyasr commit ${TINYASR_COMMIT}: ${TINYASR_FETCH_ERROR}")
  endif()

  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} checkout FETCH_HEAD
    RESULT_VARIABLE TINYASR_CHECKOUT_RESULT
    ERROR_VARIABLE TINYASR_CHECKOUT_ERROR
  )
  if(NOT TINYASR_CHECKOUT_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TINYASR_SOURCE_DIR}")
    message(FATAL_ERROR "Failed to checkout tinyasr commit: ${TINYASR_CHECKOUT_ERROR}")
  endif()
endif()

# Recover root files for checkouts created by older non-cone sparse setups.
if(EXISTS "${TINYASR_SOURCE_DIR}/src/lib.rs" AND NOT EXISTS "${TINYASR_SOURCE_DIR}/Cargo.toml")
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} sparse-checkout init
            --cone
    RESULT_VARIABLE TINYASR_SPARSE_FIX_INIT_RESULT
    ERROR_QUIET
  )
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} sparse-checkout set
            src include
    RESULT_VARIABLE TINYASR_SPARSE_FIX_RESULT
    ERROR_QUIET
  )
endif()

if(NOT EXISTS "${TINYASR_SOURCE_DIR}/Cargo.toml")
  message(FATAL_ERROR "tinyasr checkout is missing ${TINYASR_SOURCE_DIR}/Cargo.toml")
endif()

# Add small C API extensions: decoding confidence (mean token log-probability)
# for automatic language selection, and external-VAD mode so the ROS
# silero_vad_node is the only VAD inference pass.
execute_process(
  COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} apply --reverse --check
          ${TINYASR_EXTENSIONS_PATCH}
  RESULT_VARIABLE TINYASR_PATCH_APPLIED_RESULT
  OUTPUT_QUIET
  ERROR_QUIET
)
if(NOT TINYASR_PATCH_APPLIED_RESULT EQUAL 0)
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} apply --check
            ${TINYASR_EXTENSIONS_PATCH}
    RESULT_VARIABLE TINYASR_PATCH_CHECK_RESULT
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if(NOT TINYASR_PATCH_CHECK_RESULT EQUAL 0)
    # An older managed checkout may still carry a previous patch revision.
    execute_process(
      COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} checkout -- .
      RESULT_VARIABLE TINYASR_PATCH_RESET_RESULT
      ERROR_QUIET
    )
  endif()
  execute_process(
    COMMAND ${GIT_EXECUTABLE} -C ${TINYASR_SOURCE_DIR} apply --whitespace=nowarn
            ${TINYASR_EXTENSIONS_PATCH}
    RESULT_VARIABLE TINYASR_PATCH_RESULT
    ERROR_VARIABLE TINYASR_PATCH_ERROR
  )
  if(NOT TINYASR_PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to apply tinyasr extensions patch: ${TINYASR_PATCH_ERROR}")
  endif()
endif()

set(CARGO_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo-target")
set(TINYASR_STATIC_LIBRARY "${CARGO_TARGET_DIR}/release/libtinyasr.a")

add_custom_target(tinyasr_build ALL
  COMMAND ${CMAKE_COMMAND} -E env CARGO_TARGET_DIR=${CARGO_TARGET_DIR}
          ${CARGO_EXECUTABLE} build --release --features c-api
  WORKING_DIRECTORY ${TINYASR_SOURCE_DIR}
  BYPRODUCTS ${TINYASR_STATIC_LIBRARY}
  COMMENT "Building tinyasr static library with Cargo"
  VERBATIM
)

install(FILES
  ${TINYASR_SOURCE_DIR}/include/tinyasr.h
  ${TINYASR_SOURCE_DIR}/include/tinylid.h
  DESTINATION include
)

install(FILES ${TINYASR_STATIC_LIBRARY} DESTINATION lib)

install(FILES ${TINYASR_SOURCE_DIR}/LICENSE
  DESTINATION share/${PROJECT_NAME}
  RENAME LICENSE
)

ament_export_include_directories(include)
ament_export_libraries(tinyasr)
ament_export_dependencies(Threads)
ament_package()
