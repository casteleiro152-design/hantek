# HantekScope - Stage 1: Windows USB Device Check

This is the first technical milestone for a custom Windows application for the Hantek 1008C.

## What this build does
- Enumerates currently present Windows Plug-and-Play devices.
- Searches device descriptions, manufacturer strings, hardware IDs and instance IDs for possible Hantek/1008C matches.
- Displays the information needed to identify the USB device for the next integration step.
- Does not replace, install, uninstall or modify any driver.
- Does not acquire or display oscilloscope waveforms yet.

## Why this is the first milestone
The exact Windows driver interface and USB protocol must be confirmed before implementing waveform acquisition. The original Hantek software/driver should remain installed during this test. Do not use Zadig or replace the driver at this stage.

## Build the EXE with GitHub
1. Create a new GitHub repository, for example `HantekScope`.
2. Upload the contents of this folder to the repository root (including `.github`).
3. Open the repository's **Actions** tab.
4. If GitHub asks, enable Actions for the repository.
5. Wait for **Build Windows EXE** to finish with a green check.
6. Open the completed workflow run. Under **Artifacts**, download `HantekScopeDeviceCheck-Windows-x64`.
7. Extract the downloaded ZIP. Run `HantekScopeDeviceCheck.exe` on the Windows PC where the Hantek driver is installed.

## Test procedure
1. Leave the original Hantek driver installed.
2. Connect the Hantek 1008C directly to the PC by USB and turn it on if required.
3. Run this checker and click **Refresh USB devices**.
4. Copy the entire report, especially `Hardware IDs` and `Instance ID`, and share it for the next step.

If no Hantek match appears, do not assume the device is unsupported. Some drivers expose a generic device name. The report can still help us identify it.

## Current limitations
This is a device-identification utility, not the final oscilloscope. It intentionally avoids guessing the device's VID/PID, USB endpoints, sample format, channel interleaving, calibration constants or driver API. Those details must be established from the connected device and a verified protocol/driver implementation before waveform code is written.
