cmake_minimum_required(VERSION 3.10)

set(gui fl)
set(Gui Fl)
set(GUI FL)
set(WIDGET Fl_Widget*)
set(EVENT int)

set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_STANDARD 11)

function(dump_variable)
  if (SO${GUI}_VERBOSE)
    foreach(f ${ARGN})
      if (DEFINED ${f})
        message("${f} = ${${f}}")
      else()
        message("${f} = ***UNDEF***")
      endif()
    endforeach()
  endif()
endfunction()

function(report_prepare)
  set(multiValueArgs IF_APPLE IF_WIN32)
  cmake_parse_arguments(REPORT "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )
  if (REPORT_IF_APPLE AND APPLE)
    list(APPEND res ${REPORT_IF_APPLE})
  endif()
  if (REPORT_IF_WIN32 AND WIN32)
    list(APPEND res ${REPORT_IF_WIN32})
  endif()
  list(APPEND res ${REPORT_UNPARSED_ARGUMENTS})
  list(APPEND PACKAGE_OPTIONS ${res})
  set(PACKAGE_OPTIONS "${PACKAGE_OPTIONS}" PARENT_SCOPE)
endfunction(report_prepare)

set(SO${GUI}_MAJOR_VERSION 0)
set(SO${GUI}_MINOR_VERSION 11)
set(SO${GUI}_MICRO_VERSION 1)
set(SO${GUI}_BETA_VERSION)
set(SO${GUI}_VERSION ${SO${GUI}_MAJOR_VERSION}.${SO${GUI}_MINOR_VERSION}.${SO${GUI}_MICRO_VERSION}${SO${GUI}_BETA_VERSION})

project(So${Gui} VERSION ${SO${GUI}_MAJOR_VERSION}.${SO${GUI}_MINOR_VERSION}.${SO${GUI}_MICRO_VERSION})
string(TOLOWER ${PROJECT_NAME} PROJECT_NAME_LOWER)

# ############################################################################
# these will be removed after upgrading CMake minimum version to 3.9.6
set(PROJECT_DESCRIPTION   "SoFl is a fltk Gui-toolkit binding for Coin")
# ############################################################################
 
string(TIMESTAMP SO${GUI}_BUILD_YEAR "%Y")
math(EXPR SO${GUI}_SO_VERSION ${PROJECT_VERSION_MAJOR}*20)
set(VERSION ${SO${GUI}_VERSION})

if(POLICY CMP0072)
  # get rid of OpenGL GLVND warning from CMake 3.11
  cmake_policy(SET CMP0072 NEW)
endif()

if(POLICY CMP0075)
  # get rid of CMAKE_REQUIRED_LIBRARIES warning from CMake 3.12
  cmake_policy(SET CMP0075 NEW)
endif()

# ############################################################################
# Prevent in-source builds, as they often cause severe build problems
# ############################################################################

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR "${CMAKE_PROJECT_NAME} requires an out of source build. Please create a separate build directory and run 'cmake <path_to_${CMAKE_PROJECT_NAME}> [options]' from there.")
endif()

# ############################################################################
# Include necessary submodules
# ############################################################################

include(CheckCXXSourceCompiles)
include(CheckFunctionExists)
include(CheckIncludeFiles)
include(CheckLibraryExists)
include(CheckStructHasMember)
include(CheckSymbolExists)
include(CMakeDependentOption)
include(GNUInstallDirs)

# ############################################################################
# Provide options to customise the build
# ############################################################################

option(SO${GUI}_VERBOSE "Verbose build " OFF)
option(COIN_IV_EXTENSIONS "Enable extra Open Inventor extensions" ON)
option(SO${GUI}_BUILD_SHARED_LIBS "Build shared libraries" ON)
option(WITH_STATIC_DEFAULTS "Enable statically linked in default materials" ON)
option(HAVE_SPACENAV_SUPPORT "Enable Space Navigator support" ON)
option(HAVE_JOYSTICK_LINUX "Enable Linux joystick support (SoFlLinuxJoystick)" ON)
option(SO${GUI}_USE_CPACK "If enabled the cpack subrepo is mandatory" OFF)
option(SO${GUI}_BUILD_DOCUMENTATION "Build and install API documentation (requires Doxygen)." OFF)
option(SO${GUI}_BUILD_AWESOME_DOCUMENTATION "Build and install API documentation in new modern style (requires Doxygen)." OFF)
option(SO${GUI}_BUILD_TESTS "Build small test programs." OFF)
option(SO${GUI}_BUILD_UNIT_TESTS "Build unit test." OFF)
option(SO${GUI}_SANITIZE_ADDRESS "Add sanitize address options." OFF)

cmake_dependent_option(SO${GUI}_BUILD_INTERNAL_DOCUMENTATION "Document internal code not part of the API." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_MAN "Build So${Gui} man pages." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_QTHELP "Build QtHelp documentation." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_CHM "Build compressed HTML help manual (requires HTML help compiler)" OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)

cmake_dependent_option(SO${GUI}_BUILD_MAC_FRAMEWORK "Build framework instead of dylib on Mac OS X when ON. Only valid if SO${GUI}_BUILD_SHARED_LIBS is ON." OFF "APPLE;NOT IOS;SO${GUI}_BUILD_SHARED_LIBS" OFF)

report_prepare(
  COIN_IV_EXTENSIONS
  SO${GUI}_BUILD_SHARED_LIBS
  WITH_STATIC_DEFAULTS
  HAVE_SPACENAV_SUPPORT
  HAVE_JOYSTICK_LINUX
  SO${GUI}_BUILD_DOCUMENTATION
  SO${GUI}_BUILD_AWESOME_DOCUMENTATION
  SO${GUI}_BUILD_INTERNAL_DOCUMENTATION
  SO${GUI}_BUILD_DOC_MAN
  SO${GUI}_BUILD_DOC_QTHELP
  SO${GUI}_BUILD_DOC_CHM
  IF_APPLE
    SO${GUI}_BUILD_MAC_FRAMEWORK
)

# ############################################################################
# Find all necessary and optional SoFl dependencies
# ############################################################################

# Fail early if one of the required packages cannot be found

find_package(OpenGL REQUIRED)
# Use the CMake package files of FLTK 1.4: those installed by FLTK itself
# (as in the CI) and those of the Ubuntu/Debian package libfltk1.4-dev.
# SoFl does not use fluid: do not require the Debian "fluid" package.
set(FLTK_SKIP_FLUID ON)
find_package(FLTK 1.4 REQUIRED CONFIG)

# SoFl and the programs that use it must all link the same FLTK libraries:
# mixing the static and the shared FLTK duplicates its symbols. Use the
# shared FLTK libraries when available. With MSVC, FLTK builds a single
# shared library which also contains fltk_gl and fltk_images, so there are
# no fltk::gl-shared and fltk::images-shared targets.
if(TARGET fltk::fltk-shared)
  set(SO${GUI}_FLTK_LIBRARIES fltk::fltk-shared)
  set(SO${GUI}_FLTK_GL_LIBRARIES)
  set(SO${GUI}_FLTK_IMAGES_LIBRARIES)
  if(TARGET fltk::gl-shared)
    set(SO${GUI}_FLTK_GL_LIBRARIES fltk::gl-shared)
  endif()
  if(TARGET fltk::images-shared)
    set(SO${GUI}_FLTK_IMAGES_LIBRARIES fltk::images-shared)
  endif()
else()
  set(SO${GUI}_FLTK_LIBRARIES fltk::fltk)
  set(SO${GUI}_FLTK_GL_LIBRARIES fltk::gl)
  set(SO${GUI}_FLTK_IMAGES_LIBRARIES fltk::images)
endif()

# On Mac OS X, GLX is provided as a separate OpenGL implementation, different
# from the standard OpenGL framework which provides support for GLUT and native
# Mac OS X applications.
if (X11_FOUND)
  if (APPLE)
    find_path(X11_GL_INCLUDE_PATH GL/glx.h ${X11_INC_SEARCH_PATH})
    if (NOT X11_GL_INCLUDE_PATH)
      message(FATAL_ERROR "Could not find GL/glx.h")
    endif()

    find_library(X11_GL_LIB GL ${X11_LIB_SEARCH_PATH})
    if (NOT X11_GL_LIB)
      message(FATAL_ERROR "Could not find libGL.dylib")
    endif()

    find_library(X11_GLU_LIB GLU ${X11_LIB_SEARCH_PATH})
    if (NOT X11_GLU_LIB)
      message(FATAL_ERROR "Could not find libGLU.dylib")
    endif()
    set(SOFL_OPENGL_INCLUDE_DIRECTORIES ${X11_INCLUDE_DIR} ${X11_GL_INCLUDE_PATH})
    set(SOFL_OPENGL_LIBRARIES ${X11_GL_LIB} ${X11_GLU_LIB})
  else ()
    set(SOFL_OPENGL_INCLUDE_DIRECTORIES ${X11_INCLUDE_DIR} ${OPENGL_INCLUDE_DIR})
    set(SOFL_OPENGL_LIBRARIES ${OPENGL_LIBRARIES})
  endif ()
endif()

find_package(Coin)
if(NOT Coin_FOUND)
  MESSAGE(FATAL_ERROR "Coin not found: add its install prefix to CMAKE_PREFIX_PATH")
endif()

# Coin chooses between its GLX and EGL code at run time, from the current
# context, if it was built with EGL (COIN_BUILD_EGL, Coin >= 4.0.1): it then
# exports the eglglue_* functions. FLTK uses EGL on Wayland.
# SoFlOffscreen: the native offscreen context of a Coin built with EGL
# cannot be used (see src/Inventor/Fl/SoFlOffscreen.cpp).
set(SO${GUI}_COIN_HAS_EGL OFF)
if(UNIX AND NOT APPLE)
  set(CMAKE_REQUIRED_LIBRARIES Coin::Coin)
  check_cxx_source_compiles("
    extern \"C\" void eglglue_cleanup(void);
    int main() { void (*f)(void) = &eglglue_cleanup; return f ? 0 : 1; }"
    SO${GUI}_COIN_EGLGLUE)
  unset(CMAKE_REQUIRED_LIBRARIES)
  if(SO${GUI}_COIN_EGLGLUE)
    set(SO${GUI}_COIN_HAS_EGL ON)
  endif()
endif()
message(STATUS "Coin built with EGL: ${SO${GUI}_COIN_HAS_EGL}")

# ############################################################################
# Dependencies of the pkg-config file SoFl.pc
# ############################################################################
# A dependency goes in "Requires" only when pkg-config finds its own .pc
# file, with the version CMake found; otherwise its flags go in "Cflags"
# and "Libs":
# - FLTK installs no .pc file: its flags come from fltk-config, or from its
#   CMake targets when fltk-config is missing or is another FLTK version.
# - Coin installs Coin.pc, but not every distribution ships it (e.g. the
#   Debian/Ubuntu package libcoin-dev): use the Coin::Coin target then.
# - OpenGL: the .pc file of libglvnd is "gl".

# Appends the include directories and the library of an imported target to
# the variables named by cflags_var and libs_var.
function(sofl_pkg_flags_from_target target cflags_var libs_var)
  set(cflags ${${cflags_var}})
  set(libs ${${libs_var}})
  get_target_property(include_dirs ${target} INTERFACE_INCLUDE_DIRECTORIES)
  if(include_dirs)
    foreach(dir IN LISTS include_dirs)
      if(NOT dir IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        list(APPEND cflags "-I${dir}")
      endif()
    endforeach()
  endif()
  # The import library on Windows (MinGW), the library elsewhere. A target
  # can be imported in several configurations (e.g. Coin installed in Debug
  # and Release): take the one of the SoFl build, else a release one.
  set(library)
  get_target_property(imported_configs ${target} IMPORTED_CONFIGURATIONS)
  if(NOT imported_configs)
    set(imported_configs)
  endif()
  set(configs)
  if(CMAKE_BUILD_TYPE)
    string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type)
    list(APPEND configs ${CMAKE_MAP_IMPORTED_CONFIG_${build_type}} ${build_type})
  endif()
  list(APPEND configs RELEASE RELWITHDEBINFO MINSIZEREL NOCONFIG NONE ${imported_configs})
  list(REMOVE_DUPLICATES configs)
  set(candidates)
  foreach(config IN LISTS configs)
    string(TOUPPER "${config}" config)
    if(config IN_LIST imported_configs)
      list(APPEND candidates ${config})
    endif()
  endforeach()
  foreach(suffix IN ITEMS ${candidates} "")
    if(suffix)
      set(suffix "_${suffix}")
    endif()
    foreach(property IMPORTED_IMPLIB IMPORTED_LOCATION)
      get_target_property(library ${target} ${property}${suffix})
      if(library)
        break()
      endif()
    endforeach()
    if(library)
      break()
    endif()
  endforeach()
  if(library)
    list(APPEND libs "${library}")
  endif()
  set(${cflags_var} ${cflags} PARENT_SCOPE)
  set(${libs_var} ${libs} PARENT_SCOPE)
endfunction()

set(SO${GUI}_PKG_DEPS)
set(SO${GUI}_PKG_DEPS_CFLAGS)
set(SO${GUI}_PKG_DEPS_LIBS)
find_package(PkgConfig QUIET)

# Coin
if(PKG_CONFIG_FOUND)
  pkg_check_modules(SOFL_PC_COIN QUIET Coin)
endif()
if(SOFL_PC_COIN_FOUND AND SOFL_PC_COIN_VERSION VERSION_EQUAL Coin_VERSION)
  list(APPEND SO${GUI}_PKG_DEPS Coin)
else()
  sofl_pkg_flags_from_target(Coin::Coin SO${GUI}_PKG_DEPS_CFLAGS SO${GUI}_PKG_DEPS_LIBS)
endif()

# FLTK
find_program(SOFL_FLTK_CONFIG_EXECUTABLE fltk-config
             HINTS "${FLTK_DIR}/../../bin" "${FLTK_DIR}/../../../bin" "${FLTK_DIR}/../bin")
mark_as_advanced(SOFL_FLTK_CONFIG_EXECUTABLE)
set(SOFL_FLTK_CONFIG_VERSION)
if(SOFL_FLTK_CONFIG_EXECUTABLE)
  execute_process(COMMAND "${SOFL_FLTK_CONFIG_EXECUTABLE}" --version
                  OUTPUT_VARIABLE SOFL_FLTK_CONFIG_VERSION
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
endif()
if(SOFL_FLTK_CONFIG_VERSION AND SOFL_FLTK_CONFIG_VERSION VERSION_EQUAL FLTK_VERSION)
  execute_process(COMMAND "${SOFL_FLTK_CONFIG_EXECUTABLE}" --use-gl --cxxflags
                  OUTPUT_VARIABLE fltk_cflags OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND "${SOFL_FLTK_CONFIG_EXECUTABLE}" --use-gl --ldflags
                  OUTPUT_VARIABLE fltk_libs OUTPUT_STRIP_TRAILING_WHITESPACE)
  # Keep only the include paths and definitions: --cxxflags also returns
  # the compiler flags FLTK was built with.
  separate_arguments(fltk_cflags UNIX_COMMAND "${fltk_cflags}")
  foreach(flag IN LISTS fltk_cflags)
    if(flag MATCHES "^-I(.*)$")
      if(NOT CMAKE_MATCH_1 IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        list(APPEND SO${GUI}_PKG_DEPS_CFLAGS "${flag}")
      endif()
    elseif(flag MATCHES "^-D")
      list(APPEND SO${GUI}_PKG_DEPS_CFLAGS "${flag}")
    endif()
  endforeach()
  separate_arguments(fltk_libs UNIX_COMMAND "${fltk_libs}")
  list(APPEND SO${GUI}_PKG_DEPS_LIBS ${fltk_libs})
else()
  foreach(target IN LISTS SO${GUI}_FLTK_GL_LIBRARIES SO${GUI}_FLTK_LIBRARIES)
    sofl_pkg_flags_from_target(${target} SO${GUI}_PKG_DEPS_CFLAGS SO${GUI}_PKG_DEPS_LIBS)
  endforeach()
endif()

# OpenGL (on macOS -framework OpenGL is added to SO${GUI}_PKG_LIBS below)
if(PKG_CONFIG_FOUND AND NOT APPLE)
  pkg_check_modules(SOFL_PC_GL QUIET gl)
endif()
if(SOFL_PC_GL_FOUND)
  list(APPEND SO${GUI}_PKG_DEPS gl)
elseif(NOT APPLE)
  foreach(library IN LISTS OPENGL_LIBRARIES)
    if(IS_ABSOLUTE "${library}" OR library MATCHES "^-")
      list(APPEND SO${GUI}_PKG_DEPS_LIBS "${library}")
    else()
      list(APPEND SO${GUI}_PKG_DEPS_LIBS "-l${library}")
    endif()
  endforeach()
endif()

list(REMOVE_DUPLICATES SO${GUI}_PKG_DEPS_CFLAGS)
string(REPLACE ";" " " SO${GUI}_PKG_DEPS "${SO${GUI}_PKG_DEPS}")
string(REPLACE ";" " " SO${GUI}_PKG_DEPS_CFLAGS "${SO${GUI}_PKG_DEPS_CFLAGS}")
string(REPLACE ";" " " SO${GUI}_PKG_DEPS_LIBS "${SO${GUI}_PKG_DEPS_LIBS}")

# ##########################################################################
# Setup build environment
# ##########################################################################

if (SO${GUI}_SANITIZE_ADDRESS)
  if (MSVC)
    add_compile_options(/fsanitize=address)
  else()
    # AddressSanitizer, with LeakSanitizer on Linux.
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
  endif()
endif()

if(NOT CMAKE_BUILD_TYPE)
  # Has no effect for multi configuration generators (VisualStudio, Xcode).
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose type of build, options are Debug, Release, RelWithDebInfo, MinSizeRel." FORCE)
endif()
# Set common output directories for all targets built.
# First for the generic no-config case (e.g. with mingw)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
# Second, for multi-config builds (e.g. msvc)
foreach (_config ${CMAKE_CONFIGURATION_TYPES})
  string(TOUPPER ${_config} _config)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/lib")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/lib")
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/bin")
endforeach()

set(GUI_TOOLKIT_VERSION ${FLTK_VERSION_MAJOR}.${FLTK_VERSION_MINOR}.${FLTK_VERSION_PATCH})

if(WIN32)
  # config.h includes <winsock2.h>: keep <windows.h>, included by the
  # FLTK and Coin OpenGL headers, from including the old <winsock.h>,
  # which conflicts with it.
  add_compile_definitions(WIN32_LEAN_AND_MEAN)
  if(MINGW)
    set(SO${GUI}_DEFAULT_SHARED_POSTFIX "")
    set(SO${GUI}_DEFAULT_STATIC_POSTFIX "")
  else()
    # On Windows the major version number is part of the library name
    set(SO${GUI}_DEFAULT_SHARED_POSTFIX ${PROJECT_VERSION_MAJOR})
    set(SO${GUI}_DEFAULT_STATIC_POSTFIX ${PROJECT_VERSION_MAJOR}s)
  endif()
  if(SO${GUI}_BUILD_SHARED_LIBS)
    set(SO${GUI}_DEFAULT_POSTFIX ${SO${GUI}_DEFAULT_SHARED_POSTFIX})
    set(SO${GUI}_PKG_FLAGS "-DSOFL_DLL")
  else()
    set(SO${GUI}_DEFAULT_POSTFIX ${SO${GUI}_DEFAULT_STATIC_POSTFIX})
    set(SO${GUI}_PKG_FLAGS "-DSOFL_NOT_DLL")
  endif()
  set(CMAKE_RELEASE_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_MINSIZEREL_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_RELWITHDEBINFO_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_DEBUG_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX}d)
  set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME}")
elseif(APPLE)
  if(POLICY CMP0042)
    # get rid of MACOSX_RPATH warning on Mac OS X from CMake 3.12.2
    cmake_policy(SET CMP0042 NEW)
  endif()

  if(POLICY CMP0068)
    # get rid of BUILD_WITH_INSTALL_RPATH warning on Mac OS X from CMake 3.12.2
    cmake_policy(SET CMP0068 NEW)
  endif()

  if(POLICY CMP0075)
    # get rid of CMAKE_REQUIRED_LIBRARIES warning from CMake 3.12
    cmake_policy(SET CMP0075 NEW)
  endif()

  configure_file(${CMAKE_SOURCE_DIR}/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist)
  configure_file(${CMAKE_SOURCE_DIR}/version.plist.in ${CMAKE_BINARY_DIR}/version.plist)
  set(HAVE_GZDOPEN)

  #get rid of all warning related to OpenGL deprecation
  add_definitions(-DGL_SILENCE_DEPRECATION)

  if(SO${GUI}_BUILD_MAC_FRAMEWORK)
    set(SO${GUI}_MAC_FRAMEWORK ${SO${GUI}_BUILD_MAC_FRAMEWORK})
    set(SO${GUI}_MAC_FRAMEWORK_NAME "SoFl")
    set(SO${GUI}_MAC_FRAMEWORK_PREFIX "${CMAKE_INSTALL_PREFIX}")
    set(SO${GUI}_MAC_FRAMEWORK_VERSION "A") # SoFl2 will be "B", to allow parallel installations of SoFl1
    set(PACKAGING_FRAMEWORK_NAME "${SO${GUI}_MAC_FRAMEWORK_NAME}")

    # package config *.pc entries
    set(frameworkdir "${SO${GUI}_MAC_FRAMEWORK_PREFIX}/${SO${GUI}_MAC_FRAMEWORK_NAME}.framework")
    set(includedir "${frameworkdir}/Versions/${SO${GUI}_MAC_FRAMEWORK_VERSION}/Resources/include")
    set(ivincludedir "${includedir}")
    set(SO${GUI}_PKG_FLAGS "-F${SO${GUI}_MAC_FRAMEWORK_PREFIX}")
    set(SO${GUI}_PKG_LIBS "-Wl,-F${SO${GUI}_MAC_FRAMEWORK_PREFIX} -Wl,-framework,${SO${GUI}_MAC_FRAMEWORK_NAME} -Wl,-framework,Inventor -Wl,-framework,OpenGL")
  else()
    set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME} -Wl,-framework,OpenGL")
  endif()

  # Let's enable all OS X specific code
  set(SO${GUI}_MACOSX_FRAMEWORK ${SO${GUI}_BUILD_MAC_FRAMEWORK})
  set(SO${GUI}_MACOS_10 1)
  set(SO${GUI}_MACOS_10_3 1)
else()
  set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME}")
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

check_symbol_exists(__func__ "" FUNC)
check_symbol_exists(__PRETTY_FUNCTION__ "" PRETTY_FUNCTION)
check_symbol_exists(__FUNCTION__ "" FUNCTION)
if(FUNC)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __func__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __func__)
elseif(PRETTY_FUNCTION)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __PRETTY_FUNCTION__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __PRETTY_FUNCTION__)
elseif(FUNCTION)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __FUNCTION__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __FUNCTION__)
endif()

set(CMAKE_REQUIRED_INCLUDES ${SOFL_OPENGL_INCLUDE_DIRECTORIES})
set(CMAKE_REQUIRED_LIBRARIES Coin::Coin ${SOFL_OPENGL_LIBRARIES})

check_include_files(windows.h HAVE_WINDOWS_H)
if(HAVE_WINDOWS_H)
  check_include_files("windows.h;GL/gl.h" HAVE_GL_GL_H)
  check_include_files("windows.h;GL/glu.h" HAVE_GL_GLU_H)
elseif(APPLE)
  check_include_files(OpenGL/gl.h HAVE_OPENGL_GL_H)
  check_include_files(OpenGL/glu.h HAVE_OPENGL_GLU_H)
else()
  check_include_files(GL/gl.h HAVE_GL_GL_H)
  check_include_files(GL/glu.h HAVE_GL_GLU_H)
endif()

check_include_files(dirent.h HAVE_DIRENT_H)  # SoFlMaterialList: palettes on disk
# MSVC ships no <dirent.h>: the palette scan uses the minimal one in src/win32
if(MSVC AND NOT HAVE_DIRENT_H)
  set(HAVE_DIRENT_H 1)
  set(SO${GUI}_DIRENT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/win32)
endif()
check_include_files(dlfcn.h HAVE_DLFCN_H)
check_include_files(inttypes.h HAVE_INTTYPES_H)
check_include_files(memory.h HAVE_MEMORY_H)
check_include_files(netinet/in.h HAVE_NETINET_IN_H)
check_include_files(sys/types.h HAVE_SYS_TYPES_H)
if(HAVE_SYS_TYPES_H)
  check_cxx_source_compiles("
    #include <sys/types.h>
    #include <pthread.h>
    int main() { struct timespec timeout; timeout.tv_nsec = 0; return 0; }
  " HAVE_PTHREAD_TIMESPEC_NSEC)
else()
  check_cxx_source_compiles("
    #include <pthread.h>
    int main() { struct timespec timeout; timeout.tv_nsec = 0; return 0; }
  " HAVE_PTHREAD_TIMESPEC_NSEC)
endif()

check_cxx_source_compiles("
  #include <GL/gl.h>
  #include <GL/glx.h>
  int main() { (void)glXChooseVisual(0L, 0, 0L); glEnd(); return 0; }
" HAVE_GLX)

check_cxx_source_compiles("
  #include <Inventor/SbImage.h>
  int main() { SbImage::addReadImageCB(NULL, NULL); return 0; }
" HAVE_SBIMAGE_ADDREADIMAGECB)
check_cxx_source_compiles("
  #include <Inventor/nodes/SoPerspectiveCamera.h>
  int main() { SoPerspectiveCamera * c = new SoPerspectiveCamera; c->setStereoMode(SoCamera::MONOSCOPIC); return 0; }
" HAVE_SOCAMERA_SETSTEREOMODE)
check_cxx_source_compiles("
  #include <Inventor/misc/SoContextHandler.h>
  int main() { SoContextHandler::destructingContext(0); return 0; }
" HAVE_SOCONTEXTHANDLER)
check_cxx_source_compiles("
  #include <Inventor/events/SoKeyboardEvent.h>
  int main() { SoKeyboardEvent::Key key = SoKeyboardEvent::DELETE; return 0; }
" HAVE_SOKEYBOARDEVENT_DELETE)
check_cxx_source_compiles("
  #include <Inventor/events/SoMouseButtonEvent.h>
  int main() { SoMouseButtonEvent::Button button = SoMouseButtonEvent::BUTTON5; return 0; }
" HAVE_SOMOUSEBUTTONEVENT_BUTTON5)
check_cxx_source_compiles("
  #include <Inventor/nodes/SoPolygonOffset.h>
  int main() { SoPolygonOffset * p = new SoPolygonOffset; return 0; }
" HAVE_SOPOLYGONOFFSET)
check_cxx_source_compiles("
  #include <Inventor/actions/SoGLRenderAction.h>
  int main() { int num = (int) SoGLRenderAction::SORTED_LAYERS_BLEND; return 0; }
" HAVE_SORTED_LAYERS_BLEND)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLBackground.h>
  int main() { SoVRMLBackground * p = new SoVRMLBackground; return 0; }
" HAVE_SOVRMLBACKGROUND)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLFog.h>
  int main() { SoVRMLFog * p = new SoVRMLFog; return 0; }
" HAVE_SOVRMLFOG)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLMaterial.h>
  int main() { SoVRMLMaterial * p = new SoVRMLMaterial; return 0; }
" HAVE_SOVRMLMATERIAL)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLViewpoint.h>
  int main() { SoVRMLViewpoint * p = new SoVRMLViewpoint; return 0; }
" HAVE_SOVRMLVIEWPOINT)

unset(CMAKE_REQUIRED_LIBRARIES)

check_include_files(stdint.h HAVE_STDINT_H)
check_include_files(stdlib.h HAVE_STDLIB_H)
check_include_files(strings.h HAVE_STRINGS_H)
check_include_files(string.h HAVE_STRING_H)
check_include_files(sys/stat.h HAVE_SYS_STAT_H)
check_include_files(sys/time.h HAVE_SYS_TIME_H)
check_include_files(unistd.h HAVE_UNISTD_H)
check_include_files("assert.h;ctype.h;errno.h;float.h;limits.h;locale.h;math.h;setjmp.h;signal.h;stdarg.h;stddef.h;stdio.h;stdlib.h;string.h;time.h" STDC_HEADERS)
if(HAVE_WINDOWS_H)
  check_include_files("windows.h;tlhelp32.h" HAVE_TLHELP32_H)
  check_cxx_source_compiles("
    #include <windows.h>
    int main() {
      CreateDirectory(NULL, NULL);
      RemoveDirectory(NULL);
      SetLastError(0);
      GetLastError();
      LocalAlloc(0, 1);
      LocalFree(NULL);
      return 0;
    }
  " HAVE_WIN32_API)
  check_symbol_exists(LoadLibrary windows.h HAVE_WIN32_LOADLIBRARY)
  if(HAVE_WIN32_LOADLIBRARY)
    set(HAVE_DYNAMIC_LINKING 1)
  endif()
  check_symbol_exists(GetEnvironmentVariable windows.h HAVE_GETENVIRONMENTVARIABLE)
endif()

set(USE_EXCEPTIONS ON)
# SoFlLinuxJoystick: the joydev API of the Linux kernel
if(HAVE_JOYSTICK_LINUX)
  check_include_files(linux/joystick.h HAVE_LINUX_JOYSTICK_H)
  if(NOT HAVE_LINUX_JOYSTICK_H)
    set(HAVE_JOYSTICK_LINUX OFF)
  endif()
endif()

set(USE_EXCEPTIONS ON)

unset(CMAKE_REQUIRED_INCLUDES)

set(PACKAGE ${PROJECT_NAME})
set(PACKAGE_DESCRIPTION "A fltk Gui-toolkit binding for Coin")
set(PACKAGE_BUGREPORT "https://github.com/coin3d/${PROJECT_NAME_LOWER}/issues")
set(PACKAGE_NAME ${PROJECT_NAME})
set(PACKAGE_STRING "${PROJECT_NAME} ${PROJECT_VERSION}")
set(PACKAGE_TARNAME ${PROJECT_NAME_LOWER})
set(PACKAGE_URL "https://github.com/coin3d/${PROJECT_NAME_LOWER}")
set(PACKAGE_VERSION ${PROJECT_VERSION})
set(PACKAGE_HOST ${CMAKE_HOST_SYSTEM_PROCESSOR}-${CMAKE_HOST_SYSTEM_NAME})
set(PACKAGE_COMPILER ${CMAKE_CXX_COMPILER})
set(PACKAGE_REQUIREMENTS "${SOFL_PKG_DEPS}")

# ############################################################################
# Setup targets in subdirectories
# ############################################################################

add_subdirectory(data)
add_subdirectory(src)

# enable_testing() before test-code: some of its programs are also
# registered as tests.
if (SO${GUI}_BUILD_UNIT_TESTS)
  enable_testing()
endif()

##### small test programs (to be run interactively)
if (SO${GUI}_BUILD_TESTS)
  add_subdirectory(test-code)
endif()

##### unit test (to be run automatically)
if (SO${GUI}_BUILD_UNIT_TESTS)
  add_subdirectory(testsuite)
endif()

############################################################################
# New CPACK section, please see the README file inside cpack.d directory.
if (SO${GUI}_USE_CPACK)
  add_subdirectory(cpack.d)
endif()


