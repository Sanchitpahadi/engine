cmake_minimum_required(VERSION 3.16)

cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY
    "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

project(Game LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Third-party root ─────────────────────────────────────────────────────────
set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")

# ── OpenGL ───────────────────────────────────────────────────────────────────
find_package(OpenGL REQUIRED)

# ── GLFW (inside third_party/dev) ────────────────────────────────────────────
find_path(GLFW_INCLUDE_DIR
    NAMES GLFW/glfw3.h
    PATHS
        "${THIRD_PARTY_DIR}/dev"
        "${THIRD_PARTY_DIR}/dev/include"
    NO_DEFAULT_PATH
)

find_library(GLFW_LIBRARY
    NAMES glfw3
    PATHS "${THIRD_PARTY_DIR}/dev/lib-vc2026"
    NO_DEFAULT_PATH
)

find_file(GLFW_DLL
    NAMES glfw3.dll
    PATHS "${THIRD_PARTY_DIR}/dev/lib-vc2026"
    NO_DEFAULT_PATH
)

if(NOT GLFW_INCLUDE_DIR OR NOT GLFW_LIBRARY OR NOT GLFW_DLL)
    message(FATAL_ERROR
        "GLFW dependencies not found. Check third_party/dev/ and third_party/dev/lib-vc2026/"
    )
endif()

add_library(glfw SHARED IMPORTED GLOBAL)
set_target_properties(glfw PROPERTIES
    IMPORTED_IMPLIB "${GLFW_LIBRARY}"
    IMPORTED_LOCATION "${GLFW_DLL}"
    INTERFACE_INCLUDE_DIRECTORIES "${GLFW_INCLUDE_DIR}"
)

# ── Engine Sources ───────────────────────────────────────────────────────────
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/engine/*.cpp"
)

# ── Third-Party Sources ──────────────────────────────────────────────────────
set(THIRD_PARTY_SOURCES
    "${THIRD_PARTY_DIR}/glad/glad.c"
    "${THIRD_PARTY_DIR}/stb/stb_image.cpp"
    "${THIRD_PARTY_DIR}/imgui/imgui.cpp"
    "${THIRD_PARTY_DIR}/imgui/imgui_draw.cpp"
    "${THIRD_PARTY_DIR}/imgui/imgui_tables.cpp"
    "${THIRD_PARTY_DIR}/imgui/imgui_widgets.cpp"
    "${THIRD_PARTY_DIR}/imgui/backends/imgui_impl_glfw.cpp"
    "${THIRD_PARTY_DIR}/imgui/backends/imgui_impl_opengl3.cpp"
    "${THIRD_PARTY_DIR}/imguizmo/ImGuizmo.cpp"
)

# ── Executable ───────────────────────────────────────────────────────────────
add_executable(Game
    ${ENGINE_SOURCES}
    ${THIRD_PARTY_SOURCES}
)

target_include_directories(Game PRIVATE
    # Engine modules
    "${CMAKE_SOURCE_DIR}/engine"
    "${CMAKE_SOURCE_DIR}/engine/Core"
    "${CMAKE_SOURCE_DIR}/engine/ECS"
    "${CMAKE_SOURCE_DIR}/engine/ECS/Components"
    "${CMAKE_SOURCE_DIR}/engine/Scene"
    "${CMAKE_SOURCE_DIR}/engine/Assets"
    "${CMAKE_SOURCE_DIR}/engine/Physics"
    "${CMAKE_SOURCE_DIR}/engine/Renderer"
    "${CMAKE_SOURCE_DIR}/engine/Renderer/OpenGL"
    "${CMAKE_SOURCE_DIR}/engine/Editor"
    "${CMAKE_SOURCE_DIR}/engine/Editor/Panels"

    # Third-party dependencies
    "${THIRD_PARTY_DIR}/dev"
    "${THIRD_PARTY_DIR}/dev/Glad"
    "${THIRD_PARTY_DIR}/dev/glm"
    "${THIRD_PARTY_DIR}/stb"
    "${GLFW_INCLUDE_DIR}"
    "${THIRD_PARTY_DIR}/imgui"
    "${THIRD_PARTY_DIR}/imgui/backends"
    "${THIRD_PARTY_DIR}/imguizmo"
    "${THIRD_PARTY_DIR}/cgltf"
)

target_link_libraries(Game PRIVATE
    OpenGL::GL
    glfw
)

# ── Post-build asset & runtime copies ────────────────────────────────────────
add_custom_command(TARGET Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${GLFW_DLL}"
        "$<TARGET_FILE_DIR:Game>"
)

add_custom_command(TARGET Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Resources"
        "$<TARGET_FILE_DIR:Game>/Resources"
)

set_property(TARGET Game PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Game>"
)
