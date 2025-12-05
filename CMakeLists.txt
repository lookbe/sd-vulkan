cmake_minimum_required(VERSION 3.16)
project(sd-vulkan LANGUAGES C CXX)

# ---------------------------------------------------------------------
# C++ standard
# ---------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------
# Output directories per configuration (Debug/Release/RelWithDebInfo/MinSizeRel)
# ---------------------------------------------------------------------
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOLOWER ${OUTPUTCONFIG} OUTPUTCONFIG_LOWER)
    # Set output directories for all configuration types
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/bin/${OUTPUTCONFIG_LOWER})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/bin/${OUTPUTCONFIG_LOWER})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${OUTPUTCONFIG} ${CMAKE_BINARY_DIR}/lib/${OUTPUTCONFIG_LOWER})
endforeach()

# ---------------------------------------------------------------------
# Includes
# ---------------------------------------------------------------------
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------
# Gather static libs for linking
# We use the Release libs for RelWithDebInfo and MinSizeRel
# ---------------------------------------------------------------------
file(GLOB GGML_LIBS_DEBUG    "${CMAKE_CURRENT_SOURCE_DIR}/lib/debug/*.lib")
file(GLOB GGML_LIBS_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/lib/release/*.lib")

# ---------------------------------------------------------------------
# Ensure dynamic CRT (/MD)
# ---------------------------------------------------------------------
if(MSVC)
    foreach(flag_var CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
                     CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG CMAKE_CXX_FLAGS_RELEASE)
        string(REPLACE "/MT" "/MD" ${flag_var} "${${flag_var}}")
        string(REPLACE "/MTd" "/MDd" ${flag_var} "${${flag_var}}")
    endforeach()
endif()

# ---------------------------------------------------------------------
# Auto-generate exports.def (Placeholder)
# ---------------------------------------------------------------------
set(EXPORT_DEF "${CMAKE_CURRENT_SOURCE_DIR}/src/exports.def")
# Note: Ensure src/exports.def exists, or uncomment a command to generate it.

# ---------------------------------------------------------------------
# Shared library target definition
# ---------------------------------------------------------------------
add_library(sd-vulkan SHARED
    src/sd-vulkan.cpp
    ${EXPORT_DEF}
)

set_target_properties(sd-vulkan PROPERTIES
    OUTPUT_NAME "sd-vulkan"
    LINK_FLAGS "/DEF:${EXPORT_DEF}"
)

# ---------------------------------------------------------------------
# Compiler Flags and Defines (Set AFTER add_library)
# ---------------------------------------------------------------------

# Add the /bigobj flag for MSVC
if(MSVC)
    target_compile_options(sd-vulkan PRIVATE 
        $<$<C_COMPILER_ID:MSVC>:/bigobj>
        $<$<CXX_COMPILER_ID:MSVC>:/bigobj>
    )
endif()

# Add preprocessor defines
target_compile_definitions(sd-vulkan PRIVATE
    # Required implementation define
    STB_IMAGE_WRITE_IMPLEMENTATION 
    # Optional GGML defines
    GGML_SHARED
    GGML_BUILD
    GGML_BACKEND_SHARED
    GGML_BACKEND_BUILD
)

# ---------------------------------------------------------------------
# Link static libs and Vulkan
# FIX: Include RelWithDebInfo linking
# ---------------------------------------------------------------------
target_link_libraries(sd-vulkan PRIVATE
    # GGML static libs
    $<$<CONFIG:Debug>:${GGML_LIBS_DEBUG}>
    $<$<CONFIG:Release>:${GGML_LIBS_RELEASE}>
    $<$<CONFIG:RelWithDebInfo>:${GGML_LIBS_RELEASE}> 
    $<$<CONFIG:MinSizeRel>:${GGML_LIBS_RELEASE}>
)

find_package(Vulkan REQUIRED)
target_link_libraries(sd-vulkan PRIVATE
	Vulkan::Vulkan
)

# ---------------------------------------------------------------------
# Post build message
# ---------------------------------------------------------------------
add_custom_command(TARGET sd-vulkan POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "Built sd-vulkan.dll + sd-vulkan.lib"
)

# ---------------------------------------------------------------------
# Test executable
# ---------------------------------------------------------------------
add_executable(sd_test
    src/test_main.cpp
)

target_link_libraries(sd_test PRIVATE sd-vulkan)

# ---------------------------------------------------------------------
# Copy DLL beside test executable
# ---------------------------------------------------------------------
add_custom_command(TARGET sd_test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:sd-vulkan>
        $<TARGET_FILE_DIR:sd_test>
)