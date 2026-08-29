# Wired datagram protocol v1

The UDP experiment uses a fixed big-endian header: magic `UDXD`, version,
message kind, header size, sequence, monotonic timestamp (ns), frame ID, chunk
index/count, payload length, and CRC-32. Frame chunks are independently bounded
to 1200-byte payloads and may arrive out of order. A receiver rejects malformed,
oversized, duplicate-inconsistent, and CRC-invalid data; incomplete frames expire
after a deadline.

Touch payloads contain pointer ID, `DOWN/MOVE/UP/CANCEL`, contact flags,
normalized x/y, normalized pressure, and client monotonic timestamp. Normalized
coordinates avoid DPI coupling. The production display transport remains
spacedesk initially; this format is a reusable measurement/control contract.
