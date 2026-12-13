cmake_minimum_required(VERSION 3.21)

# CI passes -DRAVEN_VERSION from the Conventional Commits since the last tag; local builds use the default.
if (NOT DEFINED RAVEN_VERSION)
	set(RAVEN_VERSION 0.1.0)
endif()
project(Raven VERSION ${RAVEN_VERSION} LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CommonLibSSE-NG (alandtse fork, ng branch) as a submodule
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/CommonLibVR CommonLibSSE EXCLUDE_FROM_ALL)
include(extern/CommonLibVR/cmake/CommonLibSSE.cmake)

file(GLOB_RECURSE RAVEN_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE RAVEN_HEADERS CONFIGURE_DEPENDS include/*.h)

add_commonlibsse_plugin(
	Raven
	NAME "Raven"
	VERSION ${RAVEN_VERSION}
	AUTHOR "Mognatti"
	SOURCES ${RAVEN_HEADERS} ${RAVEN_SOURCES}
)

target_include_directories(Raven PRIVATE include)
# CommonLib's version parser leaves the plugin version at 0.0.0.0, so the log gets the version this way.
target_compile_definitions(Raven PRIVATE RAVEN_VERSION_STRING="${RAVEN_VERSION}")
target_precompile_headers(Raven PRIVATE include/PCH.h)
target_compile_definitions(Raven PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
if (MSVC)
	target_compile_options(Raven PRIVATE /utf-8 /permissive- /Zc:preprocessor /EHsc)
endif()

# Package: data/ + the dll, laid out as a mod folder for MO2
set(RAVEN_PACKAGE "${CMAKE_BINARY_DIR}/package")
add_custom_command(TARGET Raven POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/data" "${RAVEN_PACKAGE}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${RAVEN_PACKAGE}/SKSE/Plugins"
	COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:Raven>" "${RAVEN_PACKAGE}/SKSE/Plugins/"
	COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_PDB_FILE:Raven>" "${RAVEN_PACKAGE}/SKSE/Plugins/"
)
