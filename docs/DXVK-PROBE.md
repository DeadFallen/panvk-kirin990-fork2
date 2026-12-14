# DXVK capability probe (Redmi 14C)

The PanVK Actions artifact now includes `dxvk_requirements`, a small Android ARM64 executable.
It queries the selected PanVK ICD directly and prints the Vulkan extension/feature gates used by
DXVK 3.x, push-constant limits, and BCn optimal-tiling support. It does not modify the system
driver, Vulkan settings, or files outside its working directory.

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
advertised path works correctly in a game. Runtime CTS and game tests remain separate gates.
