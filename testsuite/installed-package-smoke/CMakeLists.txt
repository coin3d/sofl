# Smoke test for an installed SoFl package.
#
# This is a stand-alone project, not part of the SoFl build: it checks
# that a consumer can find an installed SoFl with find_package() and
# build and link a small application against the exported SoFl::SoFl
# target.
#
# Usage:
#   cmake -S testsuite/installed-package-smoke -B smoke-build \
#         -DCMAKE_PREFIX_PATH="<SoFl install prefix>;<Coin prefix>"
#   cmake --build smoke-build

cmake_minimum_required(VERSION 3.16)
project(SoFlInstalledPackageSmoke CXX)

find_package(SoFl REQUIRED)

if(NOT TARGET SoFl::SoFl)
  message(FATAL_ERROR "The installed SoFl package does not provide the SoFl::SoFl target.")
endif()
message(STATUS "Found SoFl ${SoFl_VERSION}")

add_executable(sofl-smoke main.cpp)
target_link_libraries(sofl-smoke PRIVATE SoFl::SoFl)
