#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace usb_display {

inline constexpr std::uint16_t kDatagramVersion = 1;
inline constexpr std::size_t kDatagramHeaderBytes = 42;
inline constexpr std::size_t kMaxDatagramPayload = 1200;

enum class DatagramKind : std::uint8_t {
  kFrameChunk = 1,
  kTouch = 2,
  kPing = 3,
  kPong = 4,
};

struct DatagramHeader {
  DatagramKind kind = DatagramKind::kFrameChunk;
  std::uint32_t sequence = 0;
  std::uint64_t timestamp_ns = 0;
  std::uint64_t frame_id = 0;
  std::uint16_t chunk_index = 0;
  std::uint16_t chunk_count = 1;
  std::uint32_t payload_len = 0;
  std::uint32_t payload_crc32 = 0;
};

struct Datagram {
  DatagramHeader header;
  std::vector<std::uint8_t> payload;
};

struct DatagramParseResult {
  bool ok = false;
  const char* error = "";
};

std::uint32_t crc32(std::span<const std::uint8_t> bytes);
DatagramParseResult validate_datagram(const Datagram& datagram);
std::vector<std::uint8_t> serialize_datagram(const Datagram& datagram);
DatagramParseResult parse_datagram(std::span<const std::uint8_t> bytes,
                                   Datagram* out_datagram);

enum class TouchEventType : std::uint8_t {
  kDown = 1,
  kMove = 2,
  kUp = 3,
  kCancel = 4,
};

struct TouchEvent {
  std::uint32_t pointer_id = 0;
  TouchEventType type = TouchEventType::kMove;
  std::uint8_t contact_flags = 0;
  float normalized_x = 0.0F;
  float normalized_y = 0.0F;
  float pressure = 0.0F;
  std::uint64_t client_timestamp_ns = 0;
};

DatagramParseResult serialize_touch_event(const TouchEvent& event,
                                          std::vector<std::uint8_t>* out_payload);
DatagramParseResult parse_touch_event(std::span<const std::uint8_t> payload,
                                      TouchEvent* out_event);

class FrameDatagramReassembler {
 public:
  explicit FrameDatagramReassembler(std::size_t max_frame_bytes = 16 * 1024 * 1024,
                                     std::uint64_t timeout_ns = 100'000'000);

  // Returns a completed encoded frame only when all chunks arrive. Invalid
  // chunks are rejected without changing existing frame state.
  std::optional<std::vector<std::uint8_t>> push(const Datagram& datagram,
                                                 std::uint64_t now_ns);
  void expire(std::uint64_t now_ns);
  std::size_t pending_frames() const { return frames_.size(); }

 private:
  struct PendingFrame {
    std::uint16_t chunk_count = 0;
    std::size_t total_bytes = 0;
    std::uint64_t last_update_ns = 0;
    std::vector<std::vector<std::uint8_t>> chunks;
    std::vector<bool> received;
    std::size_t received_count = 0;
  };

  std::size_t max_frame_bytes_;
  std::uint64_t timeout_ns_;
  std::unordered_map<std::uint64_t, PendingFrame> frames_;
};

}  // namespace usb_display
