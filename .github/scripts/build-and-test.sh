#!/usr/bin/env bash
#
# Configure, build, install and test SoFl, then build a small stand-alone
# project against the installed package. Used by the CI on Linux and macOS,
# and runnable locally to reproduce a CI failure.
#
# Usage: build-and-test.sh <ON|OFF>
#   1st argument: build shared libraries (ON) or static libraries (OFF)
#
# Optional environment variables:
#   SOFL_CI_PREFIX_PATH  extra CMAKE_PREFIX_PATH entries (Coin and FLTK prefixes)
#   SOFL_CI_BUILD_DIR    build directory   (default: cmake_build_dir)
#   SOFL_CI_INSTALL_DIR  install directory (default: cmake_install_dir)
#   SOFL_CI_SMOKE_DIR    smoke test build directory (default: installed-package-smoke)
#   SOFL_CI_TESTS        build and run the tests (default: ON): the test-code
#                        programs and the unit and interactive tests
#                        (testsuite). The interactive tests need a display:
#                        on Linux without DISPLAY they run on Xvfb.

set -euo pipefail

readonly shared_libs="${1:?usage: build-and-test.sh <ON|OFF>}"
case "${shared_libs}" in
  ON|OFF) ;;
  *) echo "Shared libs must be ON or OFF, got: ${shared_libs}" >&2; exit 2 ;;
esac

readonly repository_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
readonly build_dir="${SOFL_CI_BUILD_DIR:-${repository_dir}/cmake_build_dir}"
readonly install_dir="${SOFL_CI_INSTALL_DIR:-${repository_dir}/cmake_install_dir}"
readonly smoke_build_dir="${SOFL_CI_SMOKE_DIR:-${repository_dir}/installed-package-smoke}"
readonly prefix_path="${SOFL_CI_PREFIX_PATH:-}"
readonly tests="${SOFL_CI_TESTS:-ON}"
case "${tests}" in
  ON|OFF) ;;
  *) echo "SOFL_CI_TESTS must be ON or OFF, got: ${tests}" >&2; exit 2 ;;
esac

generator=()
if command -v ninja > /dev/null; then
  generator=(-G Ninja)
fi

echo "::group::Configure"
cmake -S "${repository_dir}" -B "${build_dir}" ${generator[@]+"${generator[@]}"} \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="${install_dir}" \
  -DCMAKE_PREFIX_PATH="${prefix_path}" \
  -DSOFL_BUILD_SHARED_LIBS="${shared_libs}" \
  -DSOFL_BUILD_TESTS="${tests}" \
  -DSOFL_BUILD_UNIT_TESTS="${tests}"
echo "::endgroup::"

echo "::group::Build and install"
cmake --build "${build_dir}" --target install --config Release --parallel
echo "::endgroup::"

if [[ "${tests}" == "ON" ]]; then
  echo "::group::Tests"
  # --no-tests=error: fail if no test was built (e.g. Boost was not found),
  # instead of reporting success without testing anything.
  # --timeout: a test waiting on a window must fail, not block the job.
  ctest_args=(--test-dir "${build_dir}" -C Release --output-on-failure --no-tests=error --timeout 300)
  # Log each Boost.Test suite and case, to see where a test stopped.
  export BOOST_TEST_LOG_LEVEL="${BOOST_TEST_LOG_LEVEL:-test_suite}"
  if [[ "$(uname -s)" == "Linux" && -z "${DISPLAY:-}" ]]; then
    # The tests create FLTK windows, so they need an X server: use a
    # virtual one with Mesa software rendering (no GPU on the runners).
    LIBGL_ALWAYS_SOFTWARE=1 WAYLAND_DISPLAY="" FLTK_BACKEND=x11 \
      xvfb-run -a --server-args="-screen 0 1280x1024x24 -nolisten tcp" \
        ctest "${ctest_args[@]}"
  else
    ctest "${ctest_args[@]}"
  fi
  echo "::endgroup::"
fi

# A consumer finds the installed package with find_package(SoFl) and links
# the exported SoFl::SoFl target.
echo "::group::Installed package smoke test"
cmake -S "${repository_dir}/testsuite/installed-package-smoke" \
  -B "${smoke_build_dir}" ${generator[@]+"${generator[@]}"} \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="${install_dir};${prefix_path}"
cmake --build "${smoke_build_dir}" --config Release --parallel
echo "::endgroup::"
