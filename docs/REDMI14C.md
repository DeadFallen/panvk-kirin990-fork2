# Redmi 14C target

This fork is being adapted for one target only: Xiaomi Redmi 14C, MediaTek MT6769,
Mali-G52 MC2, Android 16, ARM64 userspace. The package is experimental and must not
be treated as compatible until it passes the device-side checks below.

## Important compatibility boundary

PanVK uses the stock `mali_kbase` kernel interface. The upstream project has a tested
Mali-G52 MC2 / Helio G80 device, but that does **not** prove that this phone's kernel
uAPI, gralloc, allocator, or Android 16 loader behave identically. Do not install a
build over the working system driver and do not replace system/vendor libraries.
No root or bootloader changes are required or assumed.

Before changing kernel-facing code, record on the Redmi 14C:
- Android build fingerprint and kernel release (`uname -a`);
- `/proc/version`;
- Mali kbase version/uAPI, if exposed by the stock driver;
- Vulkan device/driver properties and supported extensions from the vendor ICD;
- gralloc mapper version and buffer formats/modifiers;
- whether the device uses legacy ION or dma-heap for allocations.

The exact kernel release and kbase ABI are currently unknown. Therefore this fork
must not copy the Kirin 990 or Vivo V21s compatibility assumptions into device code.

## Build

On a Linux x86_64 build host with the Android NDK and the upstream host dependencies:

```sh
export ANDROID_NDK_ROOT=/path/to/android-ndk-r30
scripts/build-redmi14c.sh work 0.1.0-redmi14c
```

The build produces both an ARM64 AdrenoTools-compatible ZIP and a Winlator `.wcp`
package in `work/dist`. The WCP contains `profile.json` plus the ZIP payload and is
installed by the dedicated PanVK Content Manager integration. Set
`PANVK_WCP_VERSION_CODE` when you need to publish a new monotonically increasing
content version code (default: 1).

## Winlator .wcp integration

The Ludashi Winlator fork's Content Manager accepts XZ- or Zstandard-compressed tar
archives containing `profile.json` and payload files. Its current content types copy
files into the Wine imagefs; it does not install arbitrary AdrenoTools drivers into
`files/contents/adrenotools`. Consequently, merely renaming the driver ZIP to
`.wcp` would be incorrect.

The Winlator-side integration is now implemented on the Redmi 14C fork:
1. a dedicated PanVK content type and WCP profile fields are recognised;
2. the payload path is constrained to the extracted WCP directory;
3. the inner ZIP is installed only through the existing bounded, path-safe AdrenoTools importer;
4. the driver is exposed by the existing Graphics Driver and Renderer Driver selectors;
5. failed installs roll back, and removal resets both graphics and renderer selections.

The outer WCP is created by `scripts/package-winlator-wcp.sh`. This integration is
source-committed but has not yet been compiled or exercised on the phone.

## Validation gates

1. Build and ELF inspection: AArch64, Android shared object, expected Vulkan entry points.
2. Install as a separate user-space driver package; retain System/vendor fallback.
3. Confirm Vulkan loader selects PanVK and reports Mali-G52 MC2 without crashing.
4. Run basic Vulkan info, swapchain/present, memory map/flush, and shader-module tests.
5. Run Vulkan CTS smoke/regression subsets one process at a time.
6. Test Winlator Renderer Driver = System first, then PanVK; test DXVK only after Vulkan
   baseline passes. Test 32-bit and 64-bit separately; MediaTek may require
   `WRAPPER_RESOURCE_TYPE=opaque`.
7. Only then evaluate DXVK/VKD3D game compatibility.

## Current status

Build configuration and WCP packaging are parameterised for this target. No Redmi 14C
binary has been built or tested yet. Kernel ABI and runtime access to the stock Kbase
device interface remain open compatibility gates.
