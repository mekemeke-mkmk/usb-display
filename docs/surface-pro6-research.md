# Surface Pro 6 xDCI/FFU research summary

This is a redistribution-safe summary of static analysis performed on a local
Surface Pro 6 firmware package. Firmware images, extracted PE files, certificate
blobs, signatures, dumps, and raw disassembly are intentionally excluded.

## Findings

- `PlatformInit` defaults `USB_CONFIG + 0x1c0` bit 0 to zero and replaces it
  with the result of `CurrentUefiBootFfuModeVariableName` under
  `1c355a1b-200f-401f-b3a6-ee454f3081d2`.
- `SiInit` consumes that bit and takes a substantial xDCI disable path when it
  is zero, including PWRM offset `0x628` bit 24. A final OR instruction alone
  is insufficient.
- `MsFfuModeDxe` verifies a detached PKCS#7 signature over exactly a generated
  48-byte RNG salt. Embedded Surface LFF 3 CA trust anchors are required; this
  build passes an ASCII `"0"` EKU sentinel and skips separate EKU verification.
  The Current variable is a one-byte derived cache, not an ordinary user toggle.
- The FFU Loader contains a USB Function I/O stack and a Microsoft
  `045e:066b` WinUSB bulk flashing personality (`Windows Flashing Capable
  Device`). It is a boot-time flashing appliance, not a display or HID gadget.
- DSDT names xDCI as PCI D20:F1 (`_ADR=0x00140001`). In normal retail boot the
  function is removed from PCI/PSF before the OS, explaining the observed lack
  of `00:14.1` and `/sys/class/udc`.

## Practical conclusion

Linux upstream supports Intel SPT-LP `8086:9d30` through DWC3, and Windows has
UFX/UfxSynopsys, but neither can bind when firmware has removed the PCI function.
The signed FFU route is not a reproducible ordinary-OS activation mechanism.
USB-A is the most likely FFU physical route, but exact port/lane/VBUS mapping was
not proven from public firmware data.

The safe practical architecture is therefore a normal Ethernet link, not
USB-A-to-USB-A and not xDCI: main PC built-in 1GbE → Cat5e+ cable → Surface
USB 3.x Gigabit Ethernet → an existing extended-display/touch product such as
[spacedesk](https://www.spacedesk.net/). Full confidence levels and primary
source references remain in the private analysis workspace.

## Reproducibility

Only redistributable code and the SHA-256 values of the original inputs are
maintained in the private analysis workspace. No update, firmware modification,
NVRAM write, register write, or device experiment was performed.
