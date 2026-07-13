cmake_minimum_required(VERSION 3.20)
project(amp_modeller_desktop VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.91.9b
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

add_library(amp_protocol src/Protocol.cpp src/SerialPort.cpp)
target_include_directories(amp_protocol PUBLIC src)
target_compile_options(amp_protocol PRIVATE -Wall -Wextra -Wpedantic)

add_library(imgui_sdl2 STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.cpp
)
target_include_directories(imgui_sdl2 PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_sdl2 PUBLIC PkgConfig::SDL2 OpenGL::GL)

add_executable(amp_modeller_desktop src/main.cpp)
target_link_libraries(amp_modeller_desktop PRIVATE amp_protocol imgui_sdl2)
target_compile_options(amp_modeller_desktop PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_executable(protocol_test tests/ProtocolTest.cpp)
target_link_libraries(protocol_test PRIVATE amp_protocol)
add_test(NAME protocol_test COMMAND protocol_test)

install(TARGETS amp_modeller_desktop RUNTIME DESTINATION bin BUNDLE DESTINATION .)
