[![Continuous Integration Build](https://github.com/coin3d/sofl/actions/workflows/continuous-integration-workflow.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/continuous-integration-workflow.yml)
[![CodeQL Advanced](https://github.com/coin3d/sofl/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/codeql.yml)
[![Awesome Documentation Build](https://github.com/coin3d/sofl/actions/workflows/documentation-workflow.yml/badge.svg?branch=main)](https://github.com/coin3d/sofl/actions/workflows/documentation-workflow.yml)

# SoFl
Coin GUI binding for FLTK: render areas, examiner/plane/full viewers and
editors for Coin (Open Inventor) scenes in FLTK applications, with the
same API as SoQt, SoWx and SoXt.

# Requirements
- FLTK 1.4
- Coin 4
- OpenGL
- Boost (unit_test_framework), only for the unit tests

# Platforms
- Linux (X11 and Wayland): tested, built and tested in the CI
- Windows (MSVC, MSYS2) and macOS: built and tested in the CI,
  experimental

# Limitations
- Overlay planes are not supported
- Scene graph editor, material list, light editor and slider sets are
  not implemented yet (see TODO)

Known issues are listed in BUGS.txt.

# Compile

See INSTALL
