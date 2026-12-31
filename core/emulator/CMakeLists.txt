# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		CMakeLists.txt
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Build the emulator (Linux, macOS, Windows native or cross compiled)
#
# ***************************************************************************************
# ***************************************************************************************
#
#		Native :			cmake -B build/native && cmake --build build/native
#		Windows (cross) :	cmake -B build/windows
#								-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
#							cmake --build build/windows
#
#		The firmware's generated headers (core/firmware/common/include/data) must exist
#		first : "make -C core/firmware prelim" does that.
#

cmake_minimum_required(VERSION 3.16)
project(neo6502_emulator LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(FWCOMMON ${ROOT}/core/firmware/common)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/generated)

if(NOT EXISTS ${FWCOMMON}/include/data/basic_binary.h)
	message(FATAL_ERROR "Firmware generated headers are missing : run 'make -C core/firmware prelim' first.")
endif()

# ***************************************************************************************
#
#				SDL3. Building for Windows with MinGW (cross compiled, or natively without
#				an installed SDL3, e.g. in C:\SDL3), the official MinGW development package
#				is downloaded into the build directory (SHA-256 checked).
#
# ***************************************************************************************

if(MINGW AND NOT CMAKE_CROSSCOMPILING)
	find_package(SDL3 QUIET CONFIG COMPONENTS SDL3-shared) 				# an installed SDL3 wins
endif()

if(MINGW AND NOT SDL3_FOUND)
	set(SDL3_MINGW_VERSION 3.4.20)
	if(DEFINED ENV{NEO_DEPS_DIR}) 										# shared download directory (CI caches it)
		set(FETCHCONTENT_BASE_DIR "$ENV{NEO_DEPS_DIR}" CACHE PATH "Third-party downloads" FORCE)
	endif()
	include(FetchContent)
	FetchContent_Declare(sdl3_mingw
		URL https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_MINGW_VERSION}/SDL3-devel-${SDL3_MINGW_VERSION}-mingw.tar.gz
		URL_HASH SHA256=d2d3bf3fb97a90b22e908a306d7362631ef1bab229d988fe6669595dc29cd9ed
		SOURCE_SUBDIR do-not-add-subdirectory) 							# just unpack it
	FetchContent_MakeAvailable(sdl3_mingw)
	set(SDL3_DIR ${sdl3_mingw_SOURCE_DIR}/x86_64-w64-mingw32/lib/cmake/SDL3)
endif()

find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)

# ***************************************************************************************
#
#									Generated sources
#
# ***************************************************************************************

configure_file(processor/6502.def ${GEN}/6502/6502.def COPYONLY)
add_custom_command(
	OUTPUT ${GEN}/6502/__6502support.h ${GEN}/6502/__6502mnemonics.h ${GEN}/6502/__6502opcodes.h
	COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/processor/process.py
	WORKING_DIRECTORY ${GEN}/6502
	DEPENDS processor/process.py ${GEN}/6502/6502.def
	COMMENT "Generating 6502 core")

#
#		The API dispatcher is generated into the firmware's include/data, as the firmware
#		build does, but remade here whenever the API definitions change, so a stale copy
#		is never compiled.
#
file(GLOB DISPATCH_DEFINITIONS CONFIGURE_DEPENDS ${FWCOMMON}/config/*.config ${FWCOMMON}/config/*/*.inc)
add_custom_command(
	OUTPUT ${FWCOMMON}/include/data/dispatch_code.h
	COMMAND ${Python3_EXECUTABLE} scripts/makedispatch.py dispatch.config > include/data/dispatch_code.h
	WORKING_DIRECTORY ${FWCOMMON}
	DEPENDS ${DISPATCH_DEFINITIONS} ${FWCOMMON}/scripts/makedispatch.py
	COMMENT "Generating API dispatcher")

add_custom_command(
	OUTPUT ${GEN}/hid2sdl.h
	COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/mapper.py > ${GEN}/hid2sdl.h
	DEPENDS scripts/mapper.py
	COMMENT "Generating USB HID to SDL key map")

# ***************************************************************************************
#
#										Emulator
#
# ***************************************************************************************

file(GLOB FIRMWARE_SOURCES CONFIGURE_DEPENDS ${FWCOMMON}/sources/interface/*.cpp)

add_executable(neo WIN32
	src/framework/main.cpp
	src/framework/gfx.cpp
	src/framework/debugger.cpp
	src/framework/beeper.cpp
	src/core/sys_processor.cpp
	src/core/sys_debugger.cpp
	src/core/hardware.cpp
	src/core/6502.cpp
	src/core/serial_tcp.cpp
	${FIRMWARE_SOURCES}
	${GEN}/6502/__6502support.h ${GEN}/6502/__6502mnemonics.h ${GEN}/6502/__6502opcodes.h
	${GEN}/hid2sdl.h
	${FWCOMMON}/include/data/dispatch_code.h)

target_include_directories(neo PRIVATE
	${GEN}  															# first : generated files win
	include
	src/framework
	${FWCOMMON}/include)

target_compile_definitions(neo PRIVATE IBMPC INCLUDE_DEBUGGING_SUPPORT
	$<$<PLATFORM_ID:Linux>:LINUX>
	$<$<PLATFORM_ID:Darwin>:MACOS>)

target_compile_options(neo PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fpermissive>)	# GCC only
target_link_libraries(neo PRIVATE SDL3::SDL3)

enable_testing()
add_executable(cpu-timing-tests EXCLUDE_FROM_ALL
	../tests/cpu_timing.cpp
	src/core/6502.cpp)
add_dependencies(cpu-timing-tests neo)
target_include_directories(cpu-timing-tests PRIVATE
	${GEN}
	include
	${FWCOMMON}/include)
target_link_libraries(cpu-timing-tests PRIVATE SDL3::SDL3)
add_test(NAME cpu-timing COMMAND cpu-timing-tests)

if(WIN32)
	#
	#		Keep the C/C++ runtimes (and winpthread) inside neo.exe. SDL3 is only
	#		supplied as a DLL, so copy it next to the executable.
	#
	target_link_options(neo PRIVATE -static -static-libgcc -static-libstdc++)
	add_custom_command(TARGET neo POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:neo>)
endif()
