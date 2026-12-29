# CHOPPAH USB LINK

> **Since 29 Dec 2026** USB host mode is on GLOBAL > MIDI, SEL + K3: the LINK page is gone.

**Status:** firmware USB-host integration in progress; physical direct-cable operation is not supported by the current FM-1 power design.

## What this implementation uses

The pinned `fm1-base` submodule already contains the USB MIDI host stack and app API:

- `fm1.toml: usb_host = true` compiles the host stack.
- `plat_usb_host(1/0)` switches the connector between its normal USB-device role and USB-host mode at runtime.
- `plat_usb_host_state()` reports OFF / LOOKING / CONNECTED.
- `plat_usb_host_name()` reports the connected USB MIDI product name.
- `plat_midi_in()` receives host-device messages on `PORT_USB`.
- `plat_midi_send(..., TO_USB)` sends to the hosted MIDI device.

The host platform documentation is explicit: the FM-1 does **not** supply power to its USB host port. Use an externally powered USB-C host adapter/hub. A passive USB-C-to-USB-C cable between two stock FM-1s is not sufficient. This firmware change does not add a 5V boost converter, Type-C source power, or board-level role negotiation.

## First-use workflow

1. Keep the receiving FM-1 in its normal USB-device mode.
2. Connect the host FM-1 through an externally powered USB-C host adapter/hub to the receiving FM-1.
3. On the host FM-1 open GLOBAL → LINK and press ENV to enable USB host mode.
4. The page shows OFF, SEARCHING, or CONNECTED and the connected device's USB product name.
5. Configure the existing MIDI settings on both devices: the sender's MIDI TO must include USB; configure CLOCK OUT on the sender and CLOCK IN on the receiver if clock sync is wanted.
6. Press ENV again to return the host FM-1 to normal USB-device mode.

Only the host unit needs USB host mode. The other unit remains a normal USB MIDI peripheral.

## Routing and safety

- MIDI note, CC, program-change, clock and transport messages use the existing MIDI parser and output routing. No second MIDI protocol is introduced.
- The existing clock loop-prevention logic excludes the source port when forwarding clock.
- When the USB host session is lost, held MIDI pads are released and an external USB clock source is forgotten. Local audio playback is not forcibly stopped.
- USB host mode takes the connector away from its normal computer-device functions while active (USB audio, backup, mirror and firmware communication cannot be used concurrently).
- Host enumeration may briefly block the main loop while audio continues; measure UI responsiveness and clock jitter on physical units.

## Acceptance

- Host simulator scenario toggles host mode, enumerates a USB MIDI peripheral, receives MIDI, disconnects, and returns to device mode.
- Physical test with two FM-1s and a powered USB-C adapter verifies bidirectional MIDI, clock/transport, device name, disconnect/reconnect, audio continuity and no stuck notes.
- A separate hardware revision would be required to support a true single passive USB-C cable with no powered adapter: verify Type-C CC/role handling, 5V source capability, current limit, VBUS switching and reverse-current protection before claiming that.
