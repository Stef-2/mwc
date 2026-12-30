cmake_minimum_required(VERSION 4.5 FATAL_ERROR)
include(CMakePrintHelpers)
include(FetchContent)

# cmake configuration
set(PROJECT_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD ${PROJECT_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

message("using cmake version: ${CMAKE_VERSION}")

project(mwc LANGUAGES CXX)

# project configuration
set(CXX_HEADER_FILE_EXTENSION ".hpp")
set(CXX_SOURCE_FILE_EXTENSION ".cpp")
set(CXX_MODULE_FILE_EXTENSION ".cppm")
set(MWC_ASSERT "contract_assert")
set(MWC_DEBUG 1)
set(MWC_LOG 1)

# project directory paths
set(ROOT_DIR ${PROJECT_SOURCE_DIR})
set(SOURCE_DIR ${ROOT_DIR}/source)
set(SOURCE_PROJECT_DIR ${SOURCE_DIR}/${PROJECT_NAME})
set(EXTERNAL_SOURCE_DIR ${ROOT_DIR}/external)
set(SOURCE_STD_DIR ${SOURCE_DIR}/std)
set(MODULE_DIR ${SOURCE_DIR})
set(LOG_DIR ${ROOT_DIR}/log)
set(DATA_DIR ${ROOT_DIR}/data)
set(DATA_IMAGE_DIR ${DATA_DIR}/image)
set(DATA_MESH_DIR ${DATA_DIR}/mesh)
set(DATA_SHADER_DIR ${DATA_DIR}/shader)

set(FETCHCONTENT_BASE_DIR ${EXTERNAL_SOURCE_DIR})

# compile options
set(PROJECT_COMPILE_OPTIONS
    -fcontracts
    -freflection
    -fmodules
    -fstrict-enums
    -fmax-errors=1
    --embed-dir=${SOURCE_DIR}
    -fcontract-evaluation-semantic=ignore
)

# if logging is enabled, attempt to find the logging directory, if not present, generate one
if (${MWC_LOG})
  message(CHECK_START "logging is enabled, attempting to find the log directory...")
  if (EXISTS ${LOG_DIR})
    message(CHECK_PASS "logging directory found: " ${LOG_DIR})
  else ()
    message(CHECK_FAIL "logging directory not found, generating one at: " ${LOG_DIR})
    file(MAKE_DIRECTORY ${LOG_DIR})
  endif ()
endif ()

if (NOT EXISTS ${DATA_IMAGE_DIR})
  file(MAKE_DIRECTORY ${DATA_IMAGE_DIR})
endif ()
if (NOT EXISTS ${DATA_MESH_DIR})
  file(MAKE_DIRECTORY ${DATA_IMAGE_DIR})
endif ()
if (NOT EXISTS ${DATA_SHADER_DIR})
  file(MAKE_DIRECTORY ${DATA_SHADER_DIR})
endif ()

# vulkan library
find_package(Vulkan REQUIRED)
if (NOT TARGET Vulkan::HppModule)
  add_library(vulkan_cxx_module STATIC)
  add_library(Vulkan::HppModule ALIAS vulkan_cxx_module)
  target_sources(vulkan_cxx_module PUBLIC
                 FILE_SET CXX_MODULES
                 BASE_DIRS ${Vulkan_INCLUDE_DIR}
                 FILES
                 ${Vulkan_INCLUDE_DIR}/vulkan/vulkan.cppm
                 ${Vulkan_INCLUDE_DIR}/vulkan/vulkan_video.cppm
  )
  target_compile_definitions(vulkan_cxx_module PUBLIC
                             VULKAN_HPP_NO_EXCEPTIONS
                             VULKAN_HPP_RAII_NO_EXCEPTIONS
                             VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
                             VULKAN_HPP_ENABLE_STD_MODULE
                             VULKAN_HPP_STD_MODULE=std.compat
                             VULKAN_HPP_ASSERT=${MWC_ASSERT}
  )
  target_compile_options(vulkan_cxx_module PRIVATE -w ${PROJECT_COMPILE_OPTIONS})
  target_include_directories(vulkan_cxx_module PUBLIC ${Vulkan_INCLUDE_DIR})
  target_link_libraries(vulkan_cxx_module PUBLIC Vulkan::Vulkan)
endif ()

# glfw library
find_package(glfw3 CONFIG REQUIRED)

# vkfw library
FetchContent_Declare(
  vkfw
  GIT_REPOSITORY https://github.com/Cvelth/vkfw
  GIT_TAG main
  SOURCE_SUBDIR "workaround for CMAKE_EXPERIMENTAL_CXX_IMPORT_STD"
)
FetchContent_MakeAvailable(vkfw)
add_library(vkfw_cxx_module STATIC)
target_sources(vkfw_cxx_module PUBLIC
               FILE_SET CXX_MODULES
               BASE_DIRS ${vkfw_SOURCE_DIR}
               FILES
               ${vkfw_SOURCE_DIR}/include/vkfw/vkfw.cppm
)
target_compile_definitions(vkfw_cxx_module PUBLIC
                           VKFW_NO_EXCEPTIONS
                           VKFW_NO_STRUCT_CONSTRUCTORS
                           VKFW_ENABLE_STD_MODULE
                           VKFW_BUILD_WITH_STD_MODULE
                           VKFW_ENABLE_VULKAN_HPP_MODULE
                           VKFW_BUILD_WITH_VULKAN_MODULE
                           VKFW_BUILD_MODULE_VULKAN_DYNAMIC
                           VKFW_ASSERT=${MWC_ASSERT}
                           assert=${MWC_ASSERT}
                           VKFW_INLINE=inline
)
target_compile_options(vkfw_cxx_module PRIVATE -w ${PROJECT_COMPILE_OPTIONS})
target_include_directories(vkfw_cxx_module PUBLIC ${vkfw_SOURCE_DIR}/include/vkfw)
target_link_libraries(vkfw_cxx_module PRIVATE vulkan_cxx_module)

# vma library
FetchContent_Declare(vma GIT_REPOSITORY
                     https://github.com/YaaZ/VulkanMemoryAllocator-Hpp
)
FetchContent_MakeAvailable(vma)

#add_subdirectory(${vma_SOURCE_DIR}/VulkanMemoryAllocator)
add_library(vma_cxx_module STATIC)
target_include_directories(vma_cxx_module PUBLIC
                           ${vma_SOURCE_DIR}/include
                           ${vma_SOURCE_DIR}/VulkanMemoryAllocator/include
)
target_sources(vma_cxx_module PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${vma_SOURCE_DIR} FILES ${vma_SOURCE_DIR}/include/vk_mem_alloc.cppm)
target_compile_definitions(vma_cxx_module PRIVATE
                           VULKAN_HPP_STD_MODULE=std
                           VULKAN_HPP_NO_EXCEPTIONS
                           VMA_ENABLE_VULKAN_HPP_MODULE
                           #VMA_ASSERT=${MWC_ASSERT}
                           VMA_SYSTEM_ALIGNED_MALLOC=_aligned_malloc
                           VMA_SYSTEM_ALIGNED_FREE=_aligned_free
                           assert=VMA_ASSERT
)
target_compile_options(vma_cxx_module PRIVATE -w ${PROJECT_COMPILE_OPTIONS})
target_link_libraries(vma_cxx_module PRIVATE vulkan_cxx_module)

# glm library
find_package(glm CONFIG REQUIRED)
get_target_property(glm_INCLUDE_DIR glm::glm-header-only INTERFACE_INCLUDE_DIRECTORIES)
add_library(glm_cxx_module STATIC)
target_include_directories(glm_cxx_module PRIVATE
                           ${vma_SOURCE_DIR}
)
target_compile_definitions(glm_cxx_module PUBLIC
                           GLM_ENABLE_EXPERIMENTAL
                           GLM_GTC_INLINE_NAMESPACE
                           GLM_EXT_INLINE_NAMESPACE
                           GLM_GTX_INLINE_NAMESPACE
)
target_compile_options(glm_cxx_module PRIVATE -w ${PROJECT_COMPILE_OPTIONS})
target_sources(glm_cxx_module PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${glm_INCLUDE_DIR} FILES ${glm_INCLUDE_DIR}/glm/glm.cppm)

# fastgltf library
#[[
add_library(fast_gltf_module)
FetchContent_Declare(fastgltf GIT_REPOSITORY https://github.com/spnda/fastgltf GIT_TAG main)
FetchContent_MakeAvailable(fastgltf)
target_include_directories(fast_gltf_module PRIVATE ${fastgltf_SOURCE_DIR}/include)
target_sources(fast_gltf_module PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${fastgltf_SOURCE_DIR} FILES ${fastgltf_SOURCE_DIR}/src/fastgltf.ixx)
target_compile_features(fast_gltf_module PUBLIC cxx_std_26)
target_compile_definitions(fast_gltf_module PRIVATE
        FASTGLTF_COMPILE_AS_CPP20
        FASTGLTF_USE_STD_MODULE
)
target_link_libraries(fast_gltf_module PRIVATE fastgltf)]]
#[[
]]
# imgui library
FetcHContent_Declare(imgui GIT_REPOSITORY
                     https://github.com/ocornut/imgui
)
FetchContent_MakeAvailable(imgui)
add_library(imgui_static STATIC)
target_include_directories(imgui_static PRIVATE
                           ${imgui_SOURCE_DIR}
                           ${imgui_SOURCE_DIR}/backends
)
target_sources(imgui_static PRIVATE
               ${imgui_SOURCE_DIR}/imgui.cpp
               ${imgui_SOURCE_DIR}/imgui_draw.cpp
               ${imgui_SOURCE_DIR}/imgui_tables.cpp
               ${imgui_SOURCE_DIR}/imgui_widgets.cpp
               ${imgui_SOURCE_DIR}/imgui_demo.cpp
               ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
               ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)
target_link_libraries(imgui_static PUBLIC
                      glfw
                      Vulkan::Vulkan
)
FetchContent_Declare(imgui_module GIT_REPOSITORY
                     https://github.com/stripe2933/imgui-module
                     GIT_TAG main
                     # disable submodules, we're pulling them ourselves
                     #GIT_SUBMODULES ""
                     SOURCE_SUBDIR "workaround for CMAKE_EXPERIMENTAL_CXX_IMPORT_STD"
)
FetchContent_MakeAvailable(imgui_module)
add_library(imgui_cxx_module STATIC)
target_include_directories(imgui_cxx_module PRIVATE
                           ${imgui_SOURCE_DIR}
                           ${imgui_SOURCE_DIR}/backends
)
target_sources(imgui_cxx_module PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${imgui_module_SOURCE_DIR} FILES
               ${imgui_module_SOURCE_DIR}/generated/imgui.cppm
               # ${imgui_module_SOURCE_DIR}/generated/imgui_internal.cppm
               ${imgui_module_SOURCE_DIR}/generated/backends/imgui_impl_glfw.cppm
               ${imgui_module_SOURCE_DIR}/generated/backends/imgui_impl_vulkan.cppm
)
target_compile_options(imgui_cxx_module PRIVATE -w ${PROJECT_COMPILE_OPTIONS})
target_link_libraries(imgui_cxx_module PRIVATE
                      imgui_static
                      vulkan_cxx_module
)

# shader slang library
find_package(slang CONFIG REQUIRED)

# lightusd library
add_compile_definitions(TINYVDB_THREAD_PTHREAD=1)
FetchContent_Declare(
  lightusd
  GIT_REPOSITORY https://github.com/lighttransport/LightUSD
  GIT_TAG main
  GIT_SHALLOW TRUE
)
set(LIGHTUSD_WITH_USDVOL OFF CACHE BOOL "" FORCE)
set(LIGHTUSD_WITH_TYDRA ON CACHE BOOL "" FORCE)
set(LIGHTUSD_WITH_AUDIO ON CACHE BOOL "" FORCE)
set(LIGHTUSD_WITH_BUILTIN_IMAGE_LOADER ON CACHE BOOL "" FORCE)
set(LIGHTUSD_BUILD_EXAMPLES ON CACHE BOOL "" FORCE)
set(LIGHTUSD_ENABLE_NATIVE_SIMD OFF CACHE BOOL "" FORCE)
# lightusd dependencies don't work well with modern C++ versions, 17 is tested and works fine
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
FetchContent_MakeAvailable(lightusd)
set(CMAKE_CXX_STANDARD 26)

# ========== project executable ==========
add_executable(${PROJECT_NAME})
# project include directories
target_include_directories(${PROJECT_NAME} PRIVATE ${SOURCE_DIR})
# project module sources
file(GLOB_RECURSE MODULE_SOURCES CONFIGURE_DEPENDS ${MODULE_DIR}/*${CXX_MODULE_FILE_EXTENSION})
target_sources(${PROJECT_NAME} PRIVATE FILE_SET CXX_MODULES BASE_DIRS ${MODULE_DIR} FILES ${MODULE_SOURCES})
# project sources
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${SOURCE_DIR}/*${CXX_SOURCE_FILE_EXTENSION})
target_sources(${PROJECT_NAME} PRIVATE
               ${SOURCES}
)
# project compile options
target_compile_options(${PROJECT_NAME} PRIVATE
                       ${PROJECT_COMPILE_OPTIONS}
)
# project compile definitions
target_compile_definitions(${PROJECT_NAME} PRIVATE
                           $<IF:${MWC_LOG}, MWC_LOG_DIR="${LOG_DIR}", MWC_LOG_DIR="">
                           MWC_DATA_IMAGE_DIR="${DATA_IMAGE_DIR}"
                           MWC_DATA_MESH_DIR="${DATA_MESH_DIR}"
                           MWC_DATA_SHADER_DIR="${DATA_SHADER_DIR}"
                           MWC_ASSERT=${MWC_ASSERT}
)
# project libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
                      vulkan_cxx_module
                      vkfw_cxx_module
                      vma_cxx_module
                      #                      VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-Hpp
                      #VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-HppModule
                      glm_cxx_module
                      glfw
                      imgui_static
                      imgui_cxx_module
                      slang::slang
                      #                      slang::slangd
                      #                      slang::slangc
                      #GPUOpen::VulkanMemoryAllocator
                      #Vulkan::Vulkan

                      lightusd::core
                      #lightusd_textools
)
# mingw specific
if (MINGW)
  target_link_libraries(${PROJECT_NAME} PUBLIC
                        stdc++exp
  )
endif ()

# notes
#[[
    give up any hopes of building and using open usd on windows through mingw-gcc

    in case of multiple symbol definitions involving <format>:
      remove [static] from:
        static constexpr char32_t __replace = U'\uFFFD';
        static constexpr _Str_view __replace_rep = []
      if all else fails, consider:
        --allow-multiple-definition
#]]
