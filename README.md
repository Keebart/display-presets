# Keebart display presets

Design the left and right displays of a Keebart split keyboard. Use the visual designer or write a renderer in C. The simulator shows both halves as you type. You can try it without a keyboard or a Studio checkout.

[Open the simulator](https://keebart.github.io/display-presets/) · [Design a display](https://keebart.github.io/display-presets/designer.html) · [Download the starter kit](https://github.com/Keebart/display-presets/archive/refs/heads/main.zip)

## Creator guide

Try the [interactive simulator](https://keebart.github.io/display-presets/) and [display designer](https://keebart.github.io/display-presets/designer.html) in your browser. The online simulator runs the example. To preview your own exported file, follow the steps below.

### Start with the example

1. Download and unzip the starter kit. Open a terminal in the folder containing `preview.py`. You need Python 3.10 or later and a C compiler such as Clang or GCC.
2. Copy [`presets/minimal_pulse`](presets/minimal_pulse) to `presets/my_design`. In your copy of `preset.json`, change `id` to `my_design` and fill in the name, description, tagline, author and GitHub link.
3. Start your local simulator.

```sh
python3 preview.py --name my_design
```

The simulator opens in your browser and recompiles your design when you save. Only run it on code you trust. It loads a native library.

### Design both halves

Choose **Design a display**, select your screen type and drag items into place. Select an item and use the arrow keys to move it one pixel at a time. Use **Left screen** or **Right screen** to move an item between halves.

Choose **Export preset.c** and replace the matching file in your copy of the example.

| Your display | Where to save the exported file |
| --- | --- |
| OLED | `presets/my_design/oled/preset.c` |
| Sharp MiP | `presets/my_design/sharp_mip/preset.c` |

Export each screen type separately. If your design supports just one type, remove the other entry from `displays` in `preset.json` and delete its folder. Return to the simulator to check the exact pixels.

### Contribute a design

1. Check both screens while typing, switching layers and holding modifiers. Try long labels, idle screens and low battery or disconnected states where applicable.
2. Fork this repository and add only your folder under `presets/`. Use a unique ID and keep it stable. Minimal Pulse is reserved for the example.
3. [Open a pull request](https://github.com/Keebart/display-presets/compare) with a screenshot of both halves, attribution and permission to redistribute your code and artwork. Leave out compiled firmware.

## Drawing directly in C

The SDK and examples are self-contained. No Studio checkout, configuration service, hardware or signing credentials are required.

| Display | Files | Rendering |
| --- | --- | --- |
| OLED · Corne Choc Pro and Sofle Choc Pro | `oled/preset.c`, `sdk/oled_canvas.h` | 64 × 128. Implement `kso_preset_render`. Use `state->is_left` to select the side. Animation uses `now_ms`. |
| Sharp MiP · Corne Choc Pro BT, Sofle Choc Pro BT and Piantor Pro BT | `sharp_mip/preset.c`, `sdk/mip_canvas.h` | 68 × 160. Implement `ksm_preset_render_left` and `ksm_preset_render_right`. Draw only on state changes. A disconnected peripheral can have limited telemetry. |

Read the two `*_preset.h` headers for the state fields and flags. Use the SDK helpers to clip pixels and write text. Keep drawing bounded, integer-only, with at most 2 KiB of static writable data. No heap, sleeps, polling loops, device access, persistent storage, communication or input handling. Do not record key history. The firmware owns power, startup, rotation, sleep and the wireless link.

## Browser preview and builds

Run `python3 gallery.py site` with Clang and wasm-ld to build a standalone simulator for every design. Open `site/index.html`. Set `WASM_CC` to the Clang path if required. The visual designer and regular simulator also work through the local preview server.

GitHub Actions builds the supported variants in independent checkouts for pull requests and manual builds. Only merged designs appear in the public simulator. The site contains no installable firmware. The workflow accepts exact public firmware commit IDs for reproducible rebuilds. Wired boards use one application for both halves. Wireless boards use the direct left, right and dongle-mode left peripheral. Halves without screens use standard firmware. Use the browser-preview artifact to inspect your design before trying it on a keyboard.

For a local firmware build use a disposable firmware checkout with the appropriate toolchain. These commands build a wired Corne and a wireless Corne left half.

```sh
python3 build.py my_design corne_choc_pro wired /path/to/qmk out
python3 build.py my_design corne_choc_pro_bt left /path/to/zmk-config out
```

For ZMK, run inside a West workspace with `ZMK_APP` pointing to the ZMK app. Do not use your development checkout for scratch builds. The builder sets a display identity in the boot report, compiles the chosen renderer and checks the application bounds. It never writes to a keyboard.

## Review and inclusion

Passing the build makes a design eligible for human review. Reviewers check code, attribution, screen readability and power use. Accepted source is rebuilt with the supported firmware before distribution. The public workflow cannot sign a gallery. Studio accepts approved, signed entries for the specific model, role and firmware release. Firmware changes require a rebuild. Keep your folder ID stable so users can retain their selection.
