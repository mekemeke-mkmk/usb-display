#pragma once

#include <cstdint>

namespace usb_display {

struct DatagramTelemetrySnapshot {
  std::uint64_t packets_sent = 0;
  std::uint64_t packets_received = 0;
  std::uint64_t packets_lost = 0;
  std::uint64_t frames_completed = 0;
  std::uint64_t frames_dropped = 0;
  std::uint64_t bytes_sent = 0;
  std::uint64_t bytes_received = 0;
  double rtt_min_ms = 0.0;
  double rtt_mean_ms = 0.0;
  double rtt_max_ms = 0.0;
  double jitter_ms = 0.0;
};

class DatagramTelemetry {
 public:
  void packet_sent(std::uint64_t bytes);
  void packet_received(std::uint64_t bytes);
  void packet_lost(std::uint64_t count = 1);
  void ping_rtt_ns(std::uint64_t rtt_ns);
  void frame_completed();
  void frame_dropped();
  DatagramTelemetrySnapshot snapshot() const;

 private:
  DatagramTelemetrySnapshot snapshot_{};
  std::uint64_t rtt_samples_ = 0;
  double rtt_sum_ms_ = 0.0;
  double previous_rtt_ms_ = 0.0;
};

}  // namespace usb_display
