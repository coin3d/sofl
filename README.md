# SoFl

**SoFl** is a [Coin3D](https://github.com/coin3d/coin) GUI binding for [FLTK](https://www.fltk.org/).
It provides the classic Open Inventor "So*Xt*"-style API (render areas, examiner/plane/full viewers,
input devices, editors) on top of FLTK, so Coin scenes can be embedded in any FLTK application,
with the same API as SoQt, SoWx and SoXt.

[![Continuous Integration Build](https://github.com/coin3d/sofl/actions/workflows/continuous-integration-workflow.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/continuous-integration-workflow.yml)
[![CodeQL Advanced](https://github.com/coin3d/sofl/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/codeql.yml)
[![Awesome Documentation Build](https://github.com/coin3d/sofl/actions/workflows/documentation-workflow.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/documentation-workflow.yml)

## Contents

- [Supported platforms](#supported-platforms)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [CMake options](#cmake-options)
- [Using SoFl in your project](#using-sofl-in-your-project)
- [Examples and tests](#examples-and-tests)
- [Packaging with CPack](#packaging-with-cpack)
- [Known limitations](#known-limitations)
- [Contributing and support](#contributing-and-support)
- [License](#license)

## Supported platforms

| Platform | Toolchain / backend | Status |
|----------|---------------------|--------|
| Linux    | GCC, X11 and Wayland | tested, built and tested in the CI |
| Windows  | Visual Studio 2022, MSYS2 UCRT64 | built and tested in the CI, experimental |
| macOS    | Apple Clang (x86_64) | built and tested in the CI, experimental |

## Requirements

| Dependency | Version | Notes |
|------------|---------|-------|
| CMake      | ≥ 3.10  | |
| FLTK       | ≥ 1.4   | Found through its CMake package config (`FLTKConfig.cmake`). |
| Coin       | ≥ 4.0   | |
| OpenGL     | –       | |
| Boost      | ≥ 1.48  | Only for the unit tests: the headers (Boost.Test is used header-only, no library to link). |

FLTK 1.4 is not packaged by every distribution (Ubuntu 24.04 ships 1.3): build it from
[source](https://github.com/fltk/fltk) if needed, as the
[CI setup action](.github/actions/setup-fltk/action.yml) does.

On Ubuntu the other build and test dependencies can be installed with:

```sh
sudo apt-get install libboost-dev freeglut3-dev \
     libx11-dev libxext-dev libxft-dev libxinerama-dev libxcursor-dev \
     libxfixes-dev libxrender-dev libfontconfig-dev \
     xvfb xauth libgl1-mesa-dri    # to run the tests on a virtual framebuffer
```

## Quick start

The repository uses git submodules (`src/Inventor/Fl/common`, `data`, `cpack.d`), so clone recursively:

```sh
git clone --recursive https://github.com/coin3d/sofl.git
cd sofl
# already cloned without --recursive?
git submodule update --init --recursive
```

`src/Inventor/Fl/common` is required; `cpack.d` and `data` are used only for packaging and by
some examples.

Configure, build and install:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/opt/SoFl \
      -DCMAKE_PREFIX_PATH="/path/to/Coin3D;/path/to/fltk"
cmake --build build --parallel
cmake --install build        # may require sudo for system prefixes
```

- `CMAKE_INSTALL_PREFIX` defaults to `/usr/local`.
- `CMAKE_PREFIX_PATH` is only needed when Coin or FLTK are not installed in a default location.

### Windows

With Visual Studio 2022, point CMake at your Coin and FLTK installations:

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH="C:\path\to\Coin3D;C:\path\to\fltk" ^
      -DCMAKE_INSTALL_PREFIX=C:\SoFl
cmake --build build --config Release --target INSTALL
```

The [CI workflow](.github/workflows/continuous-integration-workflow.yml) shows a complete, working
Windows setup (FLTK built from source, prebuilt Coin binaries, Mesa llvmpipe for OpenGL).
See also [INSTALL](./INSTALL).

## CMake options

| Option | Default | Description |
|--------|---------|-------------|
| `SOFL_BUILD_SHARED_LIBS` | `ON` | Build a shared library (set `OFF` for static). |
| `SOFL_BUILD_TESTS` | `OFF` | Build the example/test programs in `test-code/`. |
| `SOFL_BUILD_UNIT_TESTS` | `OFF` | Build the tests in `testsuite/` (run with `ctest`). |
| `SOFL_BUILD_DOCUMENTATION` | `OFF` | Build API documentation (requires Doxygen). |
| `SOFL_BUILD_AWESOME_DOCUMENTATION` | `OFF` | Build API documentation in a modern style (requires Doxygen). |
| `SOFL_USE_CPACK` | `OFF` | Enable package generation (requires the `cpack.d` submodule). |
| `SOFL_SANITIZE_ADDRESS` | `OFF` | Compile with AddressSanitizer. |
| `SOFL_BUILD_MAC_FRAMEWORK` | `OFF` | macOS only: build a framework instead of a dylib (shared builds). |
| `HAVE_SPACENAV_SUPPORT` | `ON` | Register `SoFlSpacenavDevice` in the render areas (the device is a no-op, see Known limitations). |
| `HAVE_JOYSTICK_LINUX` | `ON` | Enable Linux joystick support (`SoFlLinuxJoystick`, needs `linux/joystick.h`); the environment variable `SOFL_JOYSTICK_DEVICE` selects the device (default `/dev/input/js0`). |
| `SOFL_VERBOSE` | `OFF` | Verbose build output. |

Run `cmake -LH build` to see every available option.

## Using SoFl in your project

After installation, SoFl provides a CMake package config that exports the `SoFl::SoFl` target:

```cmake
find_package(SoFl CONFIG REQUIRED)
target_link_libraries(my_app SoFl::SoFl)
```

On Linux, macOS and MinGW a `pkg-config` file (`SoFl.pc`) is installed as well:

```sh
c++ my_app.cpp $(pkg-config --cflags --libs SoFl) -o my_app
```

A minimal program displaying a red cone with a trackball manipulator:

```cpp
#include <Inventor/Fl/SoFl.h>
#include <Inventor/Fl/SoFlRenderArea.h>
#include <Inventor/manips/SoTrackballManip.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

int main(int, char** argv)
{
    Fl_Widget* window = SoFl::init(argv[0]);
    if (!window) return 1;

    SoSeparator* root = new SoSeparator;
    root->ref();

    SoPerspectiveCamera* camera = new SoPerspectiveCamera;
    root->addChild(camera);
    root->addChild(new SoDirectionalLight);
    root->addChild(new SoTrackballManip);

    SoMaterial* material = new SoMaterial;
    material->diffuseColor.setValue(1.0f, 0.0f, 0.0f);
    root->addChild(material);
    root->addChild(new SoCone);

    SoFlRenderArea* renderArea = new SoFlRenderArea(window);
    camera->viewAll(root, renderArea->getViewportRegion());
    renderArea->setSceneGraph(root);
    renderArea->setTitle("Trackball");
    renderArea->show();

    SoFl::show(window);
    SoFl::mainLoop();

    delete renderArea;
    root->unref();
    return 0;
}
```

This is adapted from [test-code/Mentor/02.3.Trackball.cpp](test-code/Mentor/02.3.Trackball.cpp).

## Examples and tests

Example programs live in [test-code/](test-code/) and are built with `-DSOFL_BUILD_TESTS=ON`:

| Directory | Contents |
|-----------|----------|
| `Mentor/` | Examples ported from *The Inventor Mentor* |
| `Toolmaker/` | The `SceneTumble` component of *The Inventor Toolmaker* |
| `samples/` | Samples of SGI Open Inventor (spaceball) |
| `viewers/` | Examiner, plane, full and embedded viewers, thumbwheel trims, background canvas |
| `components/` | Render area, color and material editors (own window and embedded), graph editor, material list, slider sets, clipboard, print dialog, decorations, scroll view, multi-view layouts |
| `docexamples/` | The self-contained examples of the API documentation |
| `widgets/` | Thumbwheel |
| `fltk/` | Plain FLTK experiments (buttons with images, `Fl_Flex`, OpenGL 3 window) |
| `assertdbg/` | Debugging aids: a crash, viewers created and destroyed under AddressSanitizer, a GL scene held open for screenshots |
| `data/` | Scenes read by the examples (run them from this directory) and `xvfb_runner.sh` |

Tests live in [testsuite/](testsuite/): Boost.Test unit tests (`test_sofl`, `test_sofl_devices`,
`test_sofl_widgets`, `test_sofl_viewers`) and interactive viewer checks (`test_sofl_interactive`,
run for the examiner, plane and stand-alone examiner viewers, and on Linux also with an FLTK scale
factor of 2), which drive the viewers with synthetic FLTK events and check the camera. The
interactive checks use only the public API and need no Boost, so they are built even when Boost
is not found. On Linux, `test_sofl_nodisplay_*` check that SoFl stops cleanly when there is no
display.

```sh
cmake -S . -B build -DSOFL_BUILD_TESTS=ON -DSOFL_BUILD_UNIT_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests open FLTK windows and need OpenGL, so they need a display. On Linux each interactive
check starts its own Xvfb server when `xvfb-run`, `Xvfb`, `xauth` and the Mesa software driver
are installed (CMake warns when one is missing). The unit tests use the current display; on a
headless Linux machine run them on a virtual framebuffer with the X11 backend:

```sh
FLTK_BACKEND=x11 xvfb-run -a ctest --test-dir build --output-on-failure
```

### Docker

The [Dockerfile](Dockerfile) builds Coin and FLTK from source in a clean Ubuntu image, builds SoFl
and runs the tests on Xvfb when the container starts. The image is Ubuntu 24.04 by default;
`UBUNTU_VERSION` selects another release (24.04 and 26.04 are tested):

```sh
git submodule update --init --recursive
docker build -t sofl .                                             # Ubuntu 24.04
docker build -t sofl:26.04 --build-arg UBUNTU_VERSION=26.04 .      # Ubuntu 26.04
docker run --rm sofl:26.04                                         # runs the tests
```

Other versions of Coin and FLTK are selected with `--build-arg COIN_VERSION=...` and
`--build-arg FLTK_VERSION=...`.

### Running the CI locally

The CI jobs call the scripts in [.github/scripts/](.github/scripts/), which configure, build,
install and test SoFl. You can run them locally to reproduce a CI failure:

```sh
# <shared libs ON|OFF>; SOFL_CI_PREFIX_PATH points at Coin and FLTK if they are not installed system-wide
SOFL_CI_PREFIX_PATH="/path/to/Coin3D;/path/to/fltk" .github/scripts/build-and-test.sh ON
```

On Windows (MSVC) use `build-and-test.ps1`:

```powershell
$env:SOFL_CI_COIN_DIR = "C:\path\to\Coin3D"
$env:SOFL_CI_FLTK_DIR = "C:\path\to\fltk"
.github/scripts/build-and-test.ps1 -SharedLibs ON -Tests ON
```

## Packaging with CPack

With `-DSOFL_USE_CPACK=ON`, CPack configurations for several platforms are generated in
`<build>/cpack.d/` (Debian, Fedora, CentOS, RHEL, Windows, macOS). For example:

```sh
cmake -S . -B build -DSOFL_USE_CPACK=ON
cmake --build build
cpack --config build/cpack.d/debian.cmake
```

## Known limitations

- **Overlay planes** are not supported: the overlay methods of the viewers are no-ops.
- **Space Navigator:** `SoFlSpacenavDevice` is the no-op of the `common` submodule: it gives no
  events (see [TODO](./TODO)). Use `SoFlLinuxJoystick` for a 6DOF device on Linux.
- **Front buffer:** `setDrawToFrontBufferEnable(TRUE)` is kept for the API only: FLTK swaps the
  buffers after drawing and EGL window surfaces have no front buffer.
- **Editor nodes:** `getEditor()` of `SoFlMaterialEditor` and `SoFlColorEditor` creates the
  `SoGuiMaterialEditor` / `SoGuiColorEditor` node of the `common` submodule, which leaks some
  objects when it is deleted (see [BUGS.txt](./BUGS.txt)).
- **Scrolling:** a render area must not be moved to scroll it (e.g. inside an `Fl_Scroll`),
  because GL areas are native subwindows that are not clipped to their parent. Move the Coin
  viewport instead, as [test-code/components/scrollview.cpp](test-code/components/scrollview.cpp) does.
- **Wayland:** a window resized by code shows a short flicker in the GL area.
- **Windows and macOS:** support is experimental; their CI jobs do not block merges.

See [BUGS.txt](./BUGS.txt) for the known issues, [TODO](./TODO) for planned work and
[NEWS](./NEWS) for the changes of each release.

## Contributing and support

Bug reports and feature requests are welcome on the
[issue tracker](https://github.com/coin3d/sofl/issues). Pull requests are built and tested by
GitHub Actions on Linux (shared and static) and, experimentally, on Windows with Visual Studio
(shared and static), MSYS2 UCRT64 (shared, and static with tests) and macOS.

## License

SoFl is released under the [BSD 3-Clause License](./LICENSE).
Authors are listed in [AUTHORS](./AUTHORS).
