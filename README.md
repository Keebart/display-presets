# Keebart display presets

Design the left and right displays of a Keebart split keyboard. Use the visual designer or write a renderer in C. The simulator shows both halves as you type. You can try it without a keyboard or a Studio checkout.

[Open the simulator](https://displays.keebart.com/) · [Design a display](https://displays.keebart.com/designer.html) · [Creator guide](https://displays.keebart.com/guide.html)

## Creator guide

Try both versions of **Keebart Horizon** in the [simulator](https://displays.keebart.com/). OLED shows a moonlit mountain scene. Sharp MiP shows a lighthouse and wireless status.

- [Official designs](presets/official) contain the renderers maintained by Keebart.
- [Community designs](presets/community) are contributed one folder at a time. [Fork this repository](https://github.com/Keebart/display-presets/fork), clone your fork and [submit a pull request](#submit-a-pull-request).

### Clone your fork

Replace `YOUR_USERNAME` with your GitHub username. The commands below use the example name `my_design`. Pick a unique name and use it throughout.

```sh
git clone https://github.com/YOUR_USERNAME/display-presets.git
cd display-presets
git switch -c add-my-design
```

### Create your design

You need Python 3.10 or later and a C compiler such as Clang or GCC. Run the commands from the folder containing `preview.py`.

1. Copy [`presets/official/keebart_horizon`](presets/official/keebart_horizon) to `presets/community/my_design`. Leave the official files unchanged. On macOS or Linux, run `cp -R presets/official/keebart_horizon presets/community/my_design`.
2. Edit the new folder’s `preset.json`. Set `id` to the folder name. Start with a lowercase letter and use up to 32 lowercase letters, digits or underscores. Update the name, tagline, description, author and GitHub link.
3. Start the local simulator.

```sh
python3 preview.py --name my_design
```

The simulator opens in your browser and recompiles your design when you save. Only run it on code you trust. It loads a native library.

### Design both halves

Open the [display designer](https://displays.keebart.com/designer.html), select your screen type and drag items into place. Select an item and use the arrow keys to move it one pixel at a time. Use **Left screen** or **Right screen** to move an item between halves.

Choose **Export preset.c** and replace the matching file in your community folder.

| Your display | Where to save the exported file |
| --- | --- |
| OLED | `presets/community/my_design/oled/preset.c` |
| Sharp MiP | `presets/community/my_design/sharp_mip/preset.c` |

Export each screen type separately. If your design supports just one type, remove the other entry from `displays` in `preset.json` and delete its folder. Return to the simulator to check the exact pixels.

### Submit a pull request

Check typing, layer changes, held modifiers, long labels and idle screens. For wireless displays, also check low battery and connection loss. Use **Export PNG** in the simulator for a snapshot of both halves.

Commit only your design folder. Leave compiled firmware, generated previews and local settings out of the commit.

```sh
git add presets/community/my_design
git diff --cached --stat
git commit -m "Add my display design"
git push -u origin add-my-design
```

1. [Open the comparison page](https://github.com/Keebart/display-presets/compare) and choose **compare across forks**.
2. Set the base to `Keebart/display-presets` on `main`. Select your fork and `add-my-design` as the head branch.
3. Choose **Create pull request**. Attach the PNG, list supported keyboards and explain any third-party credits and redistribution permissions.

GitHub Actions checks the preview and builds the supported firmware variants. Follow the checks on your pull request. Push fixes to the same branch to update the submission.

**What happens after review?** Merged designs appear in the [public simulator](https://displays.keebart.com/) after the site rebuilds. Installation in Studio requires a separate compatible firmware build and signed catalog from Keebart. Keep the folder ID stable for future updates.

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
