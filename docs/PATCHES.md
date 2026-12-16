# Patch series

The fixes on top of the zenithblue series, as `patches/00*.patch` (from 1.3.0 on Mesa 27;
the 1.2.x series is in `patches/mesa-26.3/`). Bold rows are the ones users notice most.

| Patch | Problem → fix |
|---|---|
| 0001 | Kernel uAPI 11.16 uses a 32-byte `MEM_IMPORT`; the driver only knew 24/40 bytes → swapchain/AHB imports failed. Retry with the old layout. |
| 0002 | Huawei gralloc has no mapper4 metadata → read width/stride/AFBC flag from Huawei's `private_handle_t`. |
| 0003 | On JM the sync-file export was disabled, so the Vulkan runtime had no SYNC_FD semaphores and Winlator's wrapper hung in `vkAcquireNextImageKHR`. Export now waits for the payload and returns a signaled (-1) fence. |
| 0004 | "Overlap" mode split the tiler heap into two 64 MiB halves → tiler out-of-memory on big frames on the G76. Off by default on Bifrost. |
| 0005, 0011, 0030, 0033 | Winlator `panvk_env.txt`: reads Download or the app-specific files directory; supports `PANVK_*`, `PAN_*`, `MESA_*`, `BIFROST_*`, and `heap_memory_percent`. A leading `!` overrides an app-set variable. |
| 0007 | Swapchain buffers from Huawei gralloc were AFBC (unusable) → request CPU-access usage so gralloc allocates them linear. |
| 0010 | Samsung (A51, AOSP 16, HIDL mapper 2.x only): import buffers as linear when no mapper metadata exists. |
| **0012** | **NieR:Automata hang:** a D3D11 compute shader with 32×30 = 960 invocations per workgroup; the G76 holds at most 384 → the barrier deadlocked and the kernel killed the job (`event=0x4`, DEVICE_LOST). New compiler pass: if all barriers are top-level, the workgroup runs as K copies per hardware invocation (960 → 5 × 192), regions between barriers are emitted once per logical invocation. |
| 0019, 0020 | **HOST_COHERENT memory not coherent** when `memoryMapPlaced` is enabled (what Wine WoW64 uses): write-combined coherent memory and explicit dma-buf cache maintenance. |
| 0021 | Global priority LOW was refused (only MEDIUM accepted). |
| 0022 | `VK_KHR_maintenance7` update-after-bind dynamic-buffer totals were 0 on Bifrost. |
| 0023 | `VK_EXT_multisampled_render_to_single_sampled` not advertised on JM: every supported CTS case failed; DXVK/VKD3D-Proton don't use it. |
| 0024 | DRM-modifier image creation crashed (NULL modifier handler) when the application's modifier list was AFBC-only. |
| 0025 | **GPU hang with images in vertex shaders**: descriptor copy job used a byte offset where it adds a buffer index; the vertex job read past its attribute table. |
| 0026 | Null image descriptors: size/level/sample queries returned 1 instead of 0; format-less storage-image loads returned non-zero. |
| 0027 | Debugging knobs used for the CTS work (`PANVK_NO_LWG`, `PANVK_TRACE_JC`, `PANVK_IMPORT_LOG`). |
| 0028 | IDVS (index-driven vertex shading) on the G76; `PANVK_V7_IDVS=0` turns it off. |
| 0029, 0030 | One device-wide shader stack buffer and `heap_memory_percent` to reduce driver/DXVK memory use. |
| 0031, 0033 | GPU profiler lines (memory, draws, shaders); `BIFROST_*` keys and `PANVK_STDERR_FILE` for shader dumps. |
| 0032 | Index-range helper jobs of indexed draws moved to the head of the batch behind one barrier. |
| **0034** | **Robust storage-buffer loads:** branchless bounded loads plus merging adjacent 32-bit reads into 16-byte loads. The merge optimization was measured primarily on G76; patch 0087 makes it opt-in for the Redmi G52 until device correctness is established. |
| **0035** | **One index-range helper job per batch** instead of one per indexed draw. |
| **0036** | Vertex shaders could read stale descriptor tables on draws without IDVS; draws now wait for their descriptor copy job. |
| 0037, 0038 | Batched index-range helpers and cheaper robust-buffer bounds checks. |
| **0039** | **Winlator Renderer Driver = PanVK: black screen.** Android release-image semaphore handling is disabled on kbase; runtime uses an empty submit. |
| 0040, 0041 | Integer compare+select fusion and vertex shader storage-load hoisting. |
| 0042 | Eden crash in `vkCmdClearAttachments`: push-descriptor storage now accounts for hardware descriptors. |
| 0043 | No-op barriers no longer end a batch; profiler reports batch splits and slow shader compiles. |
| **0044** | **Eden NieR:Automata crash:** large-workgroup splitting now handles subgroup operations. |
| 0045, 0051 | Failed-job history and richer per-batch profiler details. |
| 0046 | Bindless texture/sampler tables use a per-draw/dispatch base address. |
| **0047** | **DXVK 2.4+ black window / lost device:** zero-sized vertex-pulling allocation fixed. |
| 0048 | Job decoder: bindless texture/sampler tables are decoded. |
| **0049** | **Indexed indirect draws** (DXVK 2.7): fused and batched index-search job. |
| 0050 | Non-indexed indirect draws join the batch's helper job. |
| 0052 | Vertex-pulling VS reuses image tables while the VS and descriptors are unchanged. |
| **0053** | **Buffer-to-image copies that read past their source** are clipped to rows that exist. Hit by Winlator's BCn emulation with DXVK 2.7. |
| 0054, 0055 | Job decoder diagnostics and driver-owned uniform-buffer registers. |
| **0056** | ARMSX2/PCSX2-specific JM features, including rasterization-order attachment access and opt-in CPU index ranges/direct textures. |
| 0057, 0058 | Driver load-path logging and kbase committed-size/atom diagnostics. |
| 0059 | Opt-in CPU index range skips index buffers the GPU can write. |
| **0060** | **Less RAM:** workgroup memory shared across command buffers; varying memory trimmed when GPU is idle. |
| **0061** | **Large compute workgroups:** module-level variables are per logical invocation too. |
| 0062 | Overlap on by default only for PCSX2-based emulators. |
| 0063, 0067 | GPU errors and failed memory-map reasons written to `panvk_errors.txt`. |
| 0064, 0065 | Mesa 27 build fixes and JM indirect varying-buffer ownership. |
| **0066** | **32-bit games on legacy-ION MediaTek kernels:** placed maps use legacy ION when the newer interface is missing. |
| **0068** | **Renderer on MediaTek:** import the native handle's dma-buf, not MediaTek's `gralloc_extra` metadata fd. |
| **0069** | **Renderer on Android 16:** request linear swapchain/AHB images where needed. |
| 0070 | Huawei Bifrost fallback: if a 64-byte JM atom is rejected, retry with the 72-byte layout. The Redmi log reports 56 bytes; do not force this fallback. |
| 0071–0078 | Additional physical-device/Android capability handling, JM scheduling and draw-path optimizations; IDVS defaults are device-specific (G72/G76 evidence is not G52 validation). |
| 0079 | WIP JM performance changes: per-submit atom batching, nonblocking Kbase event reads, push-uniform reuse and shader-link caching. Not CTS-tested in this Redmi target; patch 0088 keeps batching and nonblocking reads off by default on G52, with explicit opt-in switches. |
| **0087** | **Redmi G52 correctness guard:** the 16-byte bounded SSBO load vectorizer from 0034 is off by default; `PANVK_V7_SSBO_VEC=1` opts in. Patch 0089 separately makes branchless bounded-load lowering opt-in too; the 0087-era default description is superseded. |
| **0088** | **Redmi G52 queue correctness guard:** patch 0079's nonblocking Kbase event reads and deferred per-submit atom batching are off by default; `PANVK_KBASE_NONBLOCK=1` and `PANVK_JM_SUBMIT_BATCH=1` opt in separately. |
| **0089** | **Redmi G52 shader correctness guard:** G76-measured CSEL fusion, vertex-load hoisting and branchless robust SSBO lowering are opt-in pending G52 validation. |

Diagnostics (off unless enabled in `panvk_env.txt`): swapchain pixel check, extension hiding,
failed-job batch description, GPU-time profiler, wait/latency statistics.

Not in this series but required for Winlator: Android-only WSI (`-Dplatforms=android`).
With the X11 WSI compiled in, Winlator's wrapper presents through Mesa's X11 swapchain and
DXVK fails at `vkAcquireNextImageKHR`.
