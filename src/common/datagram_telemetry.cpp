#include "usb_display/datagram_telemetry.hpp"

#include <cmath>

namespace usb_display {

void DatagramTelemetry::packet_sent(std::uint64_t bytes) {
  ++snapshot_.packets_sent;
  snapshot_.bytes_sent += bytes;
}

void DatagramTelemetry::packet_received(std::uint64_t bytes) {
  ++snapshot_.packets_received;
  snapshot_.bytes_received += bytes;
}

void DatagramTelemetry::packet_lost(std::uint64_t count) {
  snapshot_.packets_lost += count;
}

void DatagramTelemetry::ping_rtt_ns(std::uint64_t rtt_ns) {
  const double rtt_ms = static_cast<double>(rtt_ns) / 1'000'000.0;
  if (rtt_samples_ == 0) snapshot_.rtt_min_ms = rtt_ms;
  if (rtt_ms < snapshot_.rtt_min_ms) snapshot_.rtt_min_ms = rtt_ms;
  if (rtt_ms > snapshot_.rtt_max_ms) snapshot_.rtt_max_ms = rtt_ms;
  rtt_sum_ms_ += rtt_ms;
  ++rtt_samples_;
  snapshot_.rtt_mean_ms = rtt_sum_ms_ / static_cast<double>(rtt_samples_);
  if (rtt_samples_ > 1) {
    // Mean absolute successive difference is intentionally deterministic and
    // useful without assuming a clock distribution.
    snapshot_.jitter_ms += (std::abs(rtt_ms - previous_rtt_ms_) - snapshot_.jitter_ms) /
                           static_cast<double>(rtt_samples_ - 1);
  }
  previous_rtt_ms_ = rtt_ms;
}

void DatagramTelemetry::frame_completed() { ++snapshot_.frames_completed; }
void DatagramTelemetry::frame_dropped() { ++snapshot_.frames_dropped; }
DatagramTelemetrySnapshot DatagramTelemetry::snapshot() const { return snapshot_; }

}  // namespace usb_display
