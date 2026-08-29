# Wired display implementation

## Selected first path

Use the main Windows PC's built-in 1 GbE NIC, an ordinary Cat5e-or-better cable,
and a USB 3.x Gigabit Ethernet adapter on the Surface Pro 6. Evaluate
[spacedesk](https://www.spacedesk.net/) as the existing primary-side virtual
extended-display driver and Surface-side touch-capable viewer. The product is
not bundled here; obtain it only from its official distribution.

This path avoids USB-A host-to-host wiring, firmware changes, NVRAM writes,
PCI/MMIO writes, custom kernel drivers and display-driver development. The
existing TCP/JPEG MVP remains available for protocol experiments. The new UDP
datagram layer is an independent low-latency/framing experiment and does not
claim to replace spacedesk's transport.

## Longer-term path

If measured latency is inadequate, retain the same Ethernet link and evaluate
Sunshine/Moonlight with RTX 3060 NVENC and Surface hardware decoding. A true
additional display requires a separately installed virtual display/IddCx
component. A custom IddCx sender, NVENC stream, receiver and touch-injection
service is a final research path, not part of this repository's first deploy.

## Safety boundary

No firmware or Surface UEFI extraction is included in this repository. The
Surface xDCI/FFU work established that its signed FFU request is a boot-time
WinUSB flashing mechanism, not a normal-OS display gadget. Real deployment
requires separate approval for hardware connection, third-party driver
installation, network/firewall configuration and touch testing.

There is no `LICENSE` file in the upstream repository at this revision. This
project does not assign a license; maintainers should resolve that TODO before
accepting external contributions.
