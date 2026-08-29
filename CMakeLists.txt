cmake_minimum_required(VERSION 3.20)
project(usb_display LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_subdirectory(src/common)
add_subdirectory(apps/windows-sender)
add_subdirectory(apps/windows-receiver)

enable_testing()
add_executable(usb-display-datagram-smoke tests/datagram_protocol_smoke.cpp)
target_link_libraries(usb-display-datagram-smoke PRIVATE usb_display_common)
add_test(NAME datagram_protocol_smoke COMMAND usb-display-datagram-smoke)

add_executable(usb-display-protocol-smoke tests/protocol_smoke.cpp)
target_link_libraries(usb-display-protocol-smoke PRIVATE usb_display_common)
add_test(NAME protocol_smoke COMMAND usb-display-protocol-smoke)

add_executable(usb-display-frame-stream-smoke tests/frame_stream_smoke.cpp)
target_link_libraries(usb-display-frame-stream-smoke PRIVATE usb_display_common)
add_test(NAME frame_stream_smoke COMMAND usb-display-frame-stream-smoke)
