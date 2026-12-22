# Redmi 14C target

This fork targets Xiaomi Redmi 14C, MediaTek MT6769, Mali-G52 MC2, Android 16,
ARM64 userspace. The package remains experimental; basic loading and game startup
are confirmed, but rendering correctness and performance are not yet acceptable.

## Confirmed device/runtime facts

- Android 16 / SDK 36, vendor API 35, kernel 6.6.118-android15, 4 KiB pages.
- MediaTek dma-heap nodes are present; no `/dev/ion` node was visible from the
  Termux context.
- The PanVK runtime log identifies Kbase UAPI **11.46** and reports atom stride
  **56 bytes** on this device. This is the observed active runtime choice.
- GPU product ID and app-UID access to `/dev/mali0` remain unverified. Termux's
  inability to list/open a device node does not prove that Winlator is denied.
- Do not force the separate 72-byte compatibility fallback: it addresses a
  different Bifrost kernel ABI failure and is not indicated by the Redmi log.

The build label is informational metadata, not an ABI selector. The Redmi build
workflow now labels the known kernel/UAPI as
`MT6769-kernel-6.6.118-uapi-11.46`.

## Winlator package

The dedicated Winlator WCP integration recognises a PanVK content type, constrains
the payload path to the extracted WCP directory, installs the inner ZIP through
the bounded AdrenoTools importer, and exposes the driver in the Graphics Driver
and Renderer Driver selectors. Failed installs roll back.

The package is built by `scripts/build-redmi14c.sh` and
`scripts/package-winlator-wcp.sh`. The WCP version code must increase when
publishing a replacement package. The inner AdrenoTools driver ID also changes
with `versionName`; changing only the WCP version code is insufficient.

## Runtime test history

The first installed PanVK package confirmed ICD loading and advanced the test
game beyond the menu, but produced green rendering artifacts. In the Vulkan
renderer test, memory use reached about 85% and Android's UI became severely
sluggish.

The later controlled test used the **EGL renderer** with DXVK 1.12.0, Sarek,
VKD3D disabled, and PanVK selected as the driver. The game advanced further but
ran at approximately **2 FPS**, with green artifacts still present. Memory use
was about **86%**, and Android's system UI remained responsive. The game was
closed normally; the corresponding log contained no FORTIFY destroyed-mutex
message, no explicit Vulkan OOM, GPU hang, or shader compiler failure.

The log did contain frequent DXVK warnings for unsupported
`D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX` and unknown `QueryInterface` requests.
These are audit leads, not proven causes of the visible artifacts.

## Current investigation

1. **SSBO correctness:** the 16-byte bounded-load vectorizer in patch 0034 was
   measured primarily on G76. It is now opt-in for this Redmi target; branchless
   bounded-load lowering is also opt-in pending G52 validation. The guarded
   robust-load path remains the default alongside vectorization being disabled.
2. **Queue/synchronization:** patch 0079 is explicitly WIP and its submit batching
   and nonblocking Kbase event handling have not passed CTS in this target fork.
   Audit these independently before treating them as performance defaults.
3. **Textures/formats:** verify BCn emulation, format advertisement, image copies,
   and imported buffer layouts against the device's actual capabilities.
4. **D3D11 resource sharing:** investigate keyed-mutex and interface-query paths
   without assuming their warnings explain the artifacts.
5. **Performance:** use GPU/CPU profiling only after correctness is improved.
   Avoid enabling G76/G72-specific optimizations on G52 without validation.

## Validation gates

1. Build and inspect the ARM64 shared library, AdrenoTools ZIP, and Winlator WCP.
2. Confirm separate WCP import and driver selection in Winlator.
3. Confirm runtime device identification, Kbase ABI path, and swapchain/present.
4. Run buffer bounds, map/flush, texture-format, and shader correctness probes.
5. Run Vulkan CTS smoke/regression subsets on the Redmi 14C, one process at a time.
6. Test 32-bit and 64-bit Winlator workloads separately; MediaTek may require
   `WRAPPER_RESOURCE_TYPE=opaque`.
7. Evaluate DXVK 2.4.1, then 2.7.1, then 3.2 only after the Vulkan baseline passes.

## Status

PanVK loads and starts the test game, but the current result (green artifacts and
about 2 FPS in EGL) is not usable. No Redmi-specific CTS pass or full DXVK profile
has been established. The next WCP is a correctness-focused candidate, not a
claim that the rendering issue is solved.
