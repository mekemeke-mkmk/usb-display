#include "usb_display/datagram_protocol.hpp"

#include <algorithm>
#include <array>

namespace usb_display {
namespace {

constexpr std::uint32_t kCrcPolynomial = 0xEDB88320U;
constexpr std::uint32_t kMaxChunkCount = 4096;
constexpr std::array<std::uint8_t, 4> kMagic = {'U', 'D', 'X', 'D'};

void put_u16(std::vector<std::uint8_t>* out, std::uint16_t value) {
  out->push_back(static_cast<std::uint8_t>(value >> 8));
  out->push_back(static_cast<std::uint8_t>(value));
}
void put_u32(std::vector<std::uint8_t>* out, std::uint32_t value) {
  for (int shift = 24; shift >= 0; shift -= 8) {
    out->push_back(static_cast<std::uint8_t>(value >> shift));
  }
}
void put_u64(std::vector<std::uint8_t>* out, std::uint64_t value) {
  for (int shift = 56; shift >= 0; shift -= 8) {
    out->push_back(static_cast<std::uint8_t>(value >> shift));
  }
}
std::uint16_t get_u16(std::span<const std::uint8_t> in, std::size_t at) {
  return static_cast<std::uint16_t>((static_cast<std::uint16_t>(in[at]) << 8) | in[at + 1]);
}
std::uint32_t get_u32(std::span<const std::uint8_t> in, std::size_t at) {
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < 4; ++i) value = (value << 8) | in[at + i];
  return value;
}
std::uint64_t get_u64(std::span<const std::uint8_t> in, std::size_t at) {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < 8; ++i) value = (value << 8) | in[at + i];
  return value;
}

}  // namespace

std::uint32_t crc32(std::span<const std::uint8_t> bytes) {
  std::uint32_t crc = 0xFFFFFFFFU;
  for (const std::uint8_t byte : bytes) {
    crc ^= byte;
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc >> 1) ^ ((crc & 1U) != 0U ? kCrcPolynomial : 0U);
    }
  }
  return ~crc;
}

DatagramParseResult validate_datagram(const Datagram& datagram) {
  const auto& h = datagram.header;
  if (h.chunk_count == 0 || h.chunk_count > kMaxChunkCount || h.chunk_index >= h.chunk_count) {
    return {false, "invalid chunk index/count"};
  }
  if (datagram.payload.size() > kMaxDatagramPayload || h.payload_len != datagram.payload.size()) {
    return {false, "invalid payload length"};
  }
  if (h.payload_crc32 != crc32(datagram.payload)) return {false, "payload CRC mismatch"};
  if (h.kind == DatagramKind::kTouch && h.chunk_count != 1) {
    return {false, "touch must not be chunked"};
  }
  return {true, ""};
}

std::vector<std::uint8_t> serialize_datagram(const Datagram& datagram) {
  Datagram normalized = datagram;
  normalized.header.payload_len = static_cast<std::uint32_t>(normalized.payload.size());
  normalized.header.payload_crc32 = crc32(normalized.payload);
  if (!validate_datagram(normalized).ok) return {};
  std::vector<std::uint8_t> out;
  out.reserve(kDatagramHeaderBytes + normalized.payload.size());
  out.insert(out.end(), kMagic.begin(), kMagic.end());
  put_u16(&out, kDatagramVersion);
  out.push_back(static_cast<std::uint8_t>(normalized.header.kind));
  out.push_back(0);
  put_u16(&out, static_cast<std::uint16_t>(kDatagramHeaderBytes));
  put_u32(&out, normalized.header.sequence);
  put_u64(&out, normalized.header.timestamp_ns);
  put_u64(&out, normalized.header.frame_id);
  put_u16(&out, normalized.header.chunk_index);
  put_u16(&out, normalized.header.chunk_count);
  put_u32(&out, normalized.header.payload_len);
  put_u32(&out, normalized.header.payload_crc32);
  out.insert(out.end(), normalized.payload.begin(), normalized.payload.end());
  return out;
}

DatagramParseResult parse_datagram(std::span<const std::uint8_t> bytes, Datagram* out_datagram) {
  if (out_datagram == nullptr) return {false, "output pointer is null"};
  if (bytes.size() < kDatagramHeaderBytes || !std::equal(kMagic.begin(), kMagic.end(), bytes.begin())) {
    return {false, "invalid magic or truncated header"};
  }
  if (get_u16(bytes, 4) != kDatagramVersion || get_u16(bytes, 8) != kDatagramHeaderBytes) {
    return {false, "unsupported datagram version/header"};
  }
  const std::uint32_t payload_len = get_u32(bytes, 34);
  if (payload_len > kMaxDatagramPayload || bytes.size() != kDatagramHeaderBytes + payload_len) {
    return {false, "invalid datagram size"};
  }
  Datagram parsed{};
  parsed.header.kind = static_cast<DatagramKind>(bytes[6]);
  parsed.header.sequence = get_u32(bytes, 10);
  parsed.header.timestamp_ns = get_u64(bytes, 14);
  parsed.header.frame_id = get_u64(bytes, 22);
  parsed.header.chunk_index = get_u16(bytes, 30);
  parsed.header.chunk_count = get_u16(bytes, 32);
  parsed.header.payload_len = payload_len;
  parsed.header.payload_crc32 = get_u32(bytes, 38);
  parsed.payload.assign(bytes.begin() + static_cast<std::ptrdiff_t>(kDatagramHeaderBytes), bytes.end());
  const DatagramParseResult validation = validate_datagram(parsed);
  if (!validation.ok) return validation;
  *out_datagram = std::move(parsed);
  return {true, ""};
}

DatagramParseResult serialize_touch_event(const TouchEvent& event,
                                          std::vector<std::uint8_t>* out_payload) {
  if (out_payload == nullptr) return {false, "output pointer is null"};
  if (!(event.normalized_x >= 0.0F && event.normalized_x <= 1.0F &&
        event.normalized_y >= 0.0F && event.normalized_y <= 1.0F &&
        event.pressure >= 0.0F && event.pressure <= 1.0F)) {
    return {false, "touch values outside normalized range"};
  }
  out_payload->clear();
  put_u32(out_payload, event.pointer_id);
  out_payload->push_back(static_cast<std::uint8_t>(event.type));
  out_payload->push_back(event.contact_flags);
  put_u16(out_payload, 0);
  put_u16(out_payload, static_cast<std::uint16_t>(event.normalized_x * 65535.0F + 0.5F));
  put_u16(out_payload, static_cast<std::uint16_t>(event.normalized_y * 65535.0F + 0.5F));
  put_u16(out_payload, static_cast<std::uint16_t>(event.pressure * 65535.0F + 0.5F));
  put_u64(out_payload, event.client_timestamp_ns);
  return {true, ""};
}

DatagramParseResult parse_touch_event(std::span<const std::uint8_t> payload,
                                      TouchEvent* out_event) {
  constexpr std::size_t kTouchBytes = 22;
  if (out_event == nullptr) return {false, "output pointer is null"};
  if (payload.size() != kTouchBytes) return {false, "invalid touch payload size"};
  TouchEvent event{};
  event.pointer_id = get_u32(payload, 0);
  event.type = static_cast<TouchEventType>(payload[4]);
  event.contact_flags = payload[5];
  event.normalized_x = static_cast<float>(get_u16(payload, 8)) / 65535.0F;
  event.normalized_y = static_cast<float>(get_u16(payload, 10)) / 65535.0F;
  event.pressure = static_cast<float>(get_u16(payload, 12)) / 65535.0F;
  event.client_timestamp_ns = get_u64(payload, 14);
  if (event.type < TouchEventType::kDown || event.type > TouchEventType::kCancel) {
    return {false, "invalid touch event type"};
  }
  *out_event = event;
  return {true, ""};
}

FrameDatagramReassembler::FrameDatagramReassembler(std::size_t max_frame_bytes,
                                                   std::uint64_t timeout_ns)
    : max_frame_bytes_(max_frame_bytes), timeout_ns_(timeout_ns) {}

std::optional<std::vector<std::uint8_t>> FrameDatagramReassembler::push(
    const Datagram& datagram, std::uint64_t now_ns) {
  if (datagram.header.kind != DatagramKind::kFrameChunk ||
      !validate_datagram(datagram).ok || datagram.header.chunk_count == 0) return std::nullopt;
  auto [it, inserted] = frames_.try_emplace(datagram.header.frame_id);
  PendingFrame& frame = it->second;
  if (inserted) {
    frame.chunk_count = datagram.header.chunk_count;
    frame.chunks.resize(frame.chunk_count);
    frame.received.assign(frame.chunk_count, false);
  }
  if (frame.chunk_count != datagram.header.chunk_count) {
    frames_.erase(it);
    return std::nullopt;
  }
  frame.last_update_ns = now_ns;
  if (!frame.received[datagram.header.chunk_index]) {
    frame.received[datagram.header.chunk_index] = true;
    frame.chunks[datagram.header.chunk_index] = datagram.payload;
    frame.total_bytes += datagram.payload.size();
    ++frame.received_count;
  }
  if (frame.total_bytes > max_frame_bytes_) {
    frames_.erase(it);
    return std::nullopt;
  }
  if (frame.received_count != frame.chunk_count) return std::nullopt;
  std::vector<std::uint8_t> result;
  result.reserve(frame.total_bytes);
  for (const auto& chunk : frame.chunks) result.insert(result.end(), chunk.begin(), chunk.end());
  frames_.erase(it);
  return result;
}

void FrameDatagramReassembler::expire(std::uint64_t now_ns) {
  for (auto it = frames_.begin(); it != frames_.end();) {
    if (now_ns >= it->second.last_update_ns && now_ns - it->second.last_update_ns > timeout_ns_) {
      it = frames_.erase(it);
    } else {
      ++it;
    }
  }
}

}  // namespace usb_display
