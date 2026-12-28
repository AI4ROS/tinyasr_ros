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
project(tinyasr_hfhub_vendor)

include(FetchContent)
find_package(ament_cmake REQUIRED)
find_package(CURL REQUIRED)  # Add CURL as a required package

# Declare hfhub from Git repository
FetchContent_Declare(
  hfhub
  GIT_REPOSITORY https://github.com/agonzc34/huggingface-hub-cpp
  GIT_TAG        1.1.5
  GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(hfhub)

# Export targets and include directories
file(GLOB COMMON_HEADERS
  ${hfhub_SOURCE_DIR}/include/*.h
)
install(
  FILES ${COMMON_HEADERS}
  DESTINATION include
)

install(
  TARGETS hfhub
  EXPORT export_hfhub
  LIBRARY DESTINATION lib
  INCLUDES DESTINATION include
)

install(
  FILES ${hfhub_SOURCE_DIR}/LICENSE
  DESTINATION share/${PROJECT_NAME}
  RENAME LICENSE
)

# Export include directories and dependencies
ament_export_include_directories(include)
ament_export_dependencies(CURL)
ament_export_targets(export_hfhub HAS_LIBRARY_TARGET)
ament_package()