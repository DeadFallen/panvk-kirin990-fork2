# DXVK capability probe (Redmi 14C)

The PanVK Actions artifact includes `dxvk_requirements`, a small Android ARM64 executable.
It queries the packaged PanVK ICD directly and reports the DXVK 2.4.1 baseline, the descriptor
indexing gates added by 2.7.1, the common requirements of 3.2, D3D11 feature-level gates,
push-constant limits, and BCn optimal-tiling support. `robustImageAccess2` is shown only as a
diagnostic: it is not a hard requirement in the DXVK 3.2 profile. The probe does not modify the
system driver, Vulkan settings, or files outside its working directory.

## Run on the phone

1. Download the PanVK artifact from the successful **Build Redmi 14C PanVK** Actions run.
2. Extract the artifact. Keep `dxvk_requirements` and `libvulkan_panfrost.so` in the same folder.
3. In Termux, copy that folder into Termux home (Android shared storage may be mounted no-exec):
   ```sh
   cp -r /sdcard/Download/PanVK-Redmi14C-* "$HOME/panvk-probe"
   cd "$HOME/panvk-probe"
   chmod +x dxvk_requirements
   ./dxvk_requirements ./libvulkan_panfrost.so | tee dxvk-report.txt
   ```
4. Send back `dxvk-report.txt`.

The probe intentionally tests the packaged PanVK ICD, not the Android vendor ICD. It reports
advertised capabilities; it is not a Vulkan conformance test and does not prove that every
advertised path works correctly in a game. In particular, passing the feature checklist does not
clear the known Bifrost robustness2, descriptor-indexing, geometry/tessellation, or transform-
feedback CTS gaps. Redmi 14C runtime CTS and game tests remain separate gates.

## Permission note

This executable is a standalone Android process. Termux may not have permission to open the MediaTek kbase device, even when Winlator can load PanVK from its own app process. If the probe cannot create a Vulkan device or reports a device-access error, treat that as a Termux permission limitation, **not** as proof that PanVK is broken. Do not change SELinux, system-driver files, or device permissions.

For a test in the actual Winlator app context, use `panvk-report.exe` inside the same container and with the same graphics-driver/DXVK settings as the affected game; see [REPORTING.md](REPORTING.md). It reports the Vulkan device IDs and runs independent GPU compute self-tests. A failed GPU self-test is more useful for isolating PanVK than a game's rendering symptom alone.
