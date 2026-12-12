# Build and test SoFl in a clean Ubuntu image, with the same steps as the
# Linux CI job (.github/workflows/continuous-integration-workflow.yml).
#
#   docker build -t sofl .
#   docker run --rm sofl          # runs the tests on a virtual framebuffer
#
# The submodules (src/Inventor/Fl/common is required) must be checked out
# before building: git submodule update --init --recursive
#
# Ubuntu 24.04 (default) or 26.04:
#
#   docker build -t sofl:26.04 --build-arg UBUNTU_VERSION=26.04 .
#   docker run --rm sofl:26.04
#
# Coin and FLTK are built from source on both releases: the other
# packages are the same.

# Version of the Ubuntu image: 24.04 or 26.04.
ARG UBUNTU_VERSION=24.04

FROM ubuntu:${UBUNTU_VERSION}

ENV DEBIAN_FRONTEND=noninteractive

# Compiler, build tools, X11 and OpenGL development files, the Boost headers
# (Boost.Test header-only) for the unit tests, Xvfb and Mesa software
# rendering for the tests. libsimage-dev: Coin writes the image files of
# SoOffscreenRenderer (the print dialog test) with simage.
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    git \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    freeglut3-dev \
    libglu1-mesa-dev \
    libboost-dev \
    libx11-dev \
    libxext-dev \
    libxft-dev \
    libxinerama-dev \
    libxcursor-dev \
    libxfixes-dev \
    libxrender-dev \
    libfontconfig-dev \
    libsimage-dev \
    xvfb \
    xauth \
    libgl1-mesa-dri \
    tini \
    && rm -rf /var/lib/apt/lists/*

ARG COIN_VERSION=4.0.9
ARG FLTK_VERSION=1.4.4

# Coin (CMAKE_POLICY_VERSION_MINIMUM: the CMake of Ubuntu 26.04 refuses the
# old minimum versions of the CMakeLists of the sources; older CMake ignore it)
RUN git clone --depth 1 --branch v${COIN_VERSION} https://github.com/coin3d/coin.git /tmp/coin \
    && cmake -S /tmp/coin -B /tmp/coin/build -G Ninja \
         -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
         -DCMAKE_BUILD_TYPE=Release \
         -DCOIN_BUILD_TESTS=OFF \
    && cmake --build /tmp/coin/build --target install \
    && rm -rf /tmp/coin \
    && ldconfig

# FLTK 1.4 (X11 backend, as in the CI). ldconfig: the libraries of /usr/local/lib
# (also the bundled libfltk_jpeg, libfltk_png of fltk_images, which the unit
# tests link) must be found by the dynamic linker.
RUN git clone --depth 1 --branch release-${FLTK_VERSION} https://github.com/fltk/fltk /tmp/fltk \
    && cmake -S /tmp/fltk -B /tmp/fltk/build -G Ninja \
         -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
         -DCMAKE_BUILD_TYPE=Release \
         -DFLTK_BUILD_TEST=OFF \
         -DFLTK_BUILD_EXAMPLES=OFF \
         -DFLTK_BUILD_SHARED_LIBS=ON \
         -DFLTK_BACKEND_WAYLAND=OFF \
    && cmake --build /tmp/fltk/build --target install \
    && rm -rf /tmp/fltk \
    && ldconfig

WORKDIR /app
COPY . .

# Configure, build and install SoFl with the test programs and tests;
# the tests run when the container starts (they need Xvfb).
RUN SOFL_CI_TESTS=OFF .github/scripts/build-and-test.sh ON \
    && cmake -S . -B cmake_build_dir -DSOFL_BUILD_TESTS=ON -DSOFL_BUILD_UNIT_TESTS=ON \
    && cmake --build cmake_build_dir --parallel

ENV LIBGL_ALWAYS_SOFTWARE=1 FLTK_BACKEND=x11
# xvfb-run waits forever for Xvfb to be ready when it runs as PID 1: tini
# is PID 1 instead.
ENTRYPOINT ["/usr/bin/tini", "--"]
CMD ["xvfb-run", "-a", "--server-args=-screen 0 1280x1024x24 -nolisten tcp", \
     "ctest", "--test-dir", "cmake_build_dir", "--output-on-failure", "--timeout", "300"]
