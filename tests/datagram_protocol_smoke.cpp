#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

#include "usb_display/datagram_protocol.hpp"
#include "usb_display/datagram_telemetry.hpp"

namespace {
bool expect(bool condition, const char* message) {
  if (!condition) std::cerr << "[fail] " << message << "\n";
  return condition;
}

usb_display::Datagram frame(std::uint64_t id, std::uint16_t index,
                            std::uint16_t count, std::vector<std::uint8_t> payload) {
  usb_display::Datagram value{};
  value.header.kind = usb_display::DatagramKind::kFrameChunk;
  value.header.sequence = index;
  value.header.timestamp_ns = 1000 + index;
  value.header.frame_id = id;
  value.header.chunk_index = index;
  value.header.chunk_count = count;
  value.payload = std::move(payload);
  value.header.payload_len = static_cast<std::uint32_t>(value.payload.size());
  value.header.payload_crc32 = usb_display::crc32(value.payload);
  return value;
}

bool test_packet_and_touch() {
  auto packet = frame(7, 0, 1, {1, 2, 3, 4});
  const auto wire = usb_display::serialize_datagram(packet);
  usb_display::Datagram parsed{};
  bool ok = expect(usb_display::parse_datagram(wire, &parsed).ok, "datagram parse failed");
  ok &= expect(parsed.header.frame_id == 7 && parsed.payload == packet.payload, "datagram mismatch");
  usb_display::TouchEvent touch{42, usb_display::TouchEventType::kMove, 3, .25F, .75F, .5F, 900};
  std::vector<std::uint8_t> payload;
  ok &= expect(usb_display::serialize_touch_event(touch, &payload).ok, "touch serialize failed");
  usb_display::TouchEvent decoded{};
  ok &= expect(usb_display::parse_touch_event(payload, &decoded).ok, "touch parse failed");
  ok &= expect(decoded.pointer_id == 42 && decoded.contact_flags == 3 && decoded.normalized_x > .24F && decoded.normalized_x < .26F, "touch mismatch");
  return ok;
}

bool test_reassembly_order_duplicate_timeout() {
  usb_display::FrameDatagramReassembler reassembler(100, 10);
  auto a = frame(55, 0, 3, {0, 1});
  auto b = frame(55, 1, 3, {2, 3});
  auto c = frame(55, 2, 3, {4, 5});
  bool ok = expect(!reassembler.push(b, 1).has_value(), "early frame completed");
  ok &= expect(!reassembler.push(b, 2).has_value(), "duplicate changed completion");
  ok &= expect(!reassembler.push(c, 3).has_value(), "partial frame completed");
  const auto complete = reassembler.push(a, 4);
  ok &= expect(complete.has_value() && *complete == std::vector<std::uint8_t>({0, 1, 2, 3, 4, 5}), "reassembly mismatch");
  ok &= expect(reassembler.pending_frames() == 0, "completed frame retained");
  ok &= expect(!reassembler.push(a, 20).has_value(), "unexpected second frame");
  reassembler.expire(31);
  ok &= expect(reassembler.pending_frames() == 0, "expire failed");
  return ok;
}

bool test_telemetry() {
  usb_display::DatagramTelemetry telemetry;
  telemetry.packet_sent(100); telemetry.packet_received(80); telemetry.packet_lost(2);
  telemetry.ping_rtt_ns(1'000'000); telemetry.ping_rtt_ns(3'000'000);
  telemetry.frame_completed(); telemetry.frame_dropped();
  const auto snapshot = telemetry.snapshot();
  return expect(snapshot.packets_sent == 1 && snapshot.packets_received == 1 &&
                snapshot.packets_lost == 2 && snapshot.frames_completed == 1 &&
                snapshot.frames_dropped == 1 && snapshot.rtt_mean_ms == 2.0 &&
                snapshot.jitter_ms == 2.0, "telemetry mismatch");
}
}  // namespace

int main() {
  const bool ok = test_packet_and_touch() && test_reassembly_order_duplicate_timeout() && test_telemetry();
  if (!ok) return 1;
  std::cout << "[ok] datagram protocol smoke tests passed\n";
  return 0;
}
