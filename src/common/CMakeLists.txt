add_library(usb_display_common STATIC
  frame_stream.cpp
  frame_protocol.cpp
  datagram_protocol.cpp
  datagram_telemetry.cpp
)
target_include_directories(usb_display_common PUBLIC include)
