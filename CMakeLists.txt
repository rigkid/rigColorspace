file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

foreach(_dep IN ITEMS rigComponent)
	if(NOT TARGET ${_dep})
		if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
			set(_dir "${RIGKIT_ROOT}/packs/${_dep}")
		else()
			set(_dir "${CMAKE_SOURCE_DIR}/packs/${_dep}")
		endif()
		if(EXISTS "${_dir}/CMakeLists.txt")
			add_subdirectory("${_dir}" "${CMAKE_BINARY_DIR}/packs/${_dep}")
		endif()
	endif()
endforeach()

include(FetchContent)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
FetchContent_Declare(
	lcms2
	GIT_REPOSITORY https://github.com/mm2/Little-CMS.git
	GIT_TAG lcms2.16
	GIT_SHALLOW TRUE
	EXCLUDE_FROM_ALL
)
FetchContent_GetProperties(lcms2)
if(NOT lcms2_POPULATED)
	FetchContent_Populate(lcms2)
endif()
if(NOT TARGET lcms2)
	file(GLOB _lcms2_srcs "${lcms2_SOURCE_DIR}/src/*.c")
	add_library(lcms2 STATIC ${_lcms2_srcs})
	target_include_directories(lcms2 PUBLIC "${lcms2_SOURCE_DIR}/include")
	target_compile_definitions(lcms2 PRIVATE CMS_NO_REGISTER_KEYWORD=1)
	if(MSVC)
		target_compile_definitions(lcms2 PRIVATE _CRT_SECURE_NO_WARNINGS)
	endif()
	# C sources in a C++ consumer: keep MSVC from treating them as CXX.
	set_target_properties(lcms2 PROPERTIES LINKER_LANGUAGE C)
endif()

add_library(${PACK_NAME} STATIC
	src/rigColorspace.cpp
	src/rigColorspace.h
	src/CColor.h
	src/ColorConvert.cpp
	src/ColorConvert.h
	src/ColorConverter.cpp
	src/ColorConverter.h
	src/ColorIcc.cpp
	src/ColorIcc.h
	src/ColorLut.cpp
	src/ColorLut.h
	src/ColorPrefs.cpp
	src/ColorPrefs.h
	src/ColorProfiles.cpp
	src/ColorProfiles.h
	src/ColorTheory.cpp
	src/ColorTheory.h
	src/ColorHarmony.cpp
	src/ColorHarmony.h
	src/ColorSeparation.cpp
	src/ColorSeparation.h
	src/InkSetup.cpp
	src/InkSetup.h
	src/ColorSerializers.cpp
	src/ColorSerializers.h
	src/PaintSerializers.cpp
	src/PaintSerializers.h
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit)
target_link_libraries(${PACK_NAME} PRIVATE lcms2)
foreach(_dep IN ITEMS rigComponent)
	if(TARGET ${_dep})
		target_link_libraries(${PACK_NAME} PUBLIC ${_dep})
	endif()
endforeach()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/tools/colorspace_smoke.cpp")
	add_executable(colorspace_smoke "${CMAKE_CURRENT_LIST_DIR}/tools/colorspace_smoke.cpp")
	target_link_libraries(colorspace_smoke PRIVATE ${PACK_NAME})
endif()

message(STATUS "Configured pack: ${PACK_NAME} (color POD + convert / grey value / harmony / separation)")
