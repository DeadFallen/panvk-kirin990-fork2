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
- GPU product ID and kbase version/uAPI, if exposed by sysfs;
- read/write access to `/dev/mali0` from the Winlator app UID (not only Termux);
- Vulkan device/driver properties and supported extensions from the vendor ICD;
- gralloc mapper version and buffer formats/modifiers;
- available dma-heap names and whether allocations work from the app UID.

The kernel release and Android build fingerprint have already been recorded; `/proc/version`
is denied to the unprivileged shell and is not required if the other fields are available.

Confirmed from the device diagnostics: Android 16 / SDK 36, vendor API 35, kernel
6.6.118-android15, 4 KiB pages, MediaTek dma-heap nodes are present, and no
`/dev/ion` node was visible from the Termux context. The PanVK runtime log identifies Kbase UAPI 11.46 and reports atom stride 56 on this device. GPU product ID and app-UID access to `/dev/mali0` remain unverified from the available diagnostics. The observed 56-byte stride is the active runtime choice; the separate 72-byte compatibility fallback is for kernels that reject the 64-byte layout and is not a reason to force 72 bytes here. Termux's inability
to list or open a device node is not proof that the Winlator app UID is denied.

The PanVK build label is deliberately marked `uapi-unknown`: it is informational
driver metadata, not a Kbase ABI selection. Do not copy the Kirin 990 or Vivo V21s
compatibility assumptions into device code until the actual Redmi 14C probe data is known.

## Build

On a Linux x86_64 build host with the Android NDK and the upstream host dependencies:

```sh
export ANDROID_NDK_ROOT=/path/to/android-ndk-r30
scripts/build-redmi14c.sh work 0.1.1-redmi14c
```

The build produces both an ARM64 AdrenoTools-compatible ZIP and a Winlator `.wcp`
package in `work/dist`. The WCP contains `profile.json` plus the ZIP payload and is
installed by the dedicated PanVK Content Manager integration. Set
`PANVK_WCP_VERSION_CODE` when you need to publish a new monotonically increasing
content version code (default: 3). The AdrenoTools `driverId` also changes with `versionName`; incrementing only the outer WCP `versionCode` does not replace an already installed inner driver.

## Winlator .wcp integration

The original Ludashi Winlator Content Manager accepted XZ- or Zstandard-compressed
tar archives containing `profile.json` and payload files, but only copied ordinary
components into the Wine imagefs. A driver ZIP renamed to `.wcp` would therefore
not have been installed as an AdrenoTools driver.

The Winlator-side integration is now implemented on the Redmi 14C fork:
1. a dedicated PanVK content type and WCP profile fields are recognised;
2. the payload path is constrained to the extracted WCP directory;
3. the inner ZIP is installed only through the existing bounded, path-safe AdrenoTools importer;
4. the driver is exposed by the existing Graphics Driver and Renderer Driver selectors;
5. failed installs roll back, and removal resets both graphics and renderer selections.

The outer WCP is created by `scripts/package-winlator-wcp.sh`. The initial ARM64 package
was built, imported on the Redmi 14C, and appeared in the Graphics Driver selector. The user
reported an A/B difference: with the system driver the game does not progress beyond its menu;
with PanVK selected through DXVK 1.12.0, the game appears/advances further, but the rendered
image has green artifacts. The app did not crash; memory use reached about 85% and Android's
system UI became severely sluggish. This confirms basic ICD loading and partial rendering, not
correctness, stability, or conformance.

## Validation gates

1. Initial build and ELF inspection passed: AArch64 Android shared object and AdrenoTools ZIP/WCP.
2. Separate user-space WCP installation passed; System/vendor fallback remains available.
3. PanVK ICD loads and starts a game, but the Mali-G52 runtime capability report is still missing.
4. Run the bundled DXVK capability probe, then swapchain/present, memory map/flush, and shader tests.
5. Run Vulkan CTS smoke/regression subsets on the Redmi 14C, one process at a time.
6. Test Renderer Driver = System first, then PanVK; test 32-bit and 64-bit separately.
   MediaTek may require `WRAPPER_RESOURCE_TYPE=opaque`.
7. Evaluate DXVK 2.4.1, then 2.7.1, then 3.2 only after the Vulkan baseline passes.

## Current status

The initial Redmi 14C binary has been built and installed, and basic PanVK Vulkan game startup
was observed. The system-driver control case stalls at the menu, while PanVK advances further
but produces green artifacts; no app crash was observed, with memory use around 85% and severe
system-UI slowdown. Correctness and stability remain unvalidated. No Redmi-specific CTS run or complete DXVK profile check has
been completed. The kernel Kbase UAPI version is still unknown; successful initial game startup
only confirms partial runtime compatibility, not full ABI coverage.
