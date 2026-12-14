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
