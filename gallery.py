"""Generate offline browser previews, reviewed gallery frames and unsigned metadata."""

import argparse
import base64
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile
import html as h

import preview
from build import BOARDS, KINDS, ROOT, number, read, validate


def render(kind, path):
    with tempfile.TemporaryDirectory() as d:
        obj = Path(d) / "preset.o"
        subprocess.run(
            [
                "cc",
                "-std=c11",
                "-Os",
                "-ffreestanding",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-Wpedantic",
                "-I",
                str(ROOT / "sdk"),
                "-c",
                str(path),
                "-o",
                str(obj),
            ],
            check=True,
        )
        sections = subprocess.check_output(["size", str(obj)], text=True).splitlines()[1].split()
        if int(sections[1]) + int(sections[2]) > 2048:
            raise ValueError("Static data exceeds 2 KiB")
    engine = preview.LivePresetCompiler(kind, path, ROOT / "sdk")
    data = bytearray()
    try:
        wireless = kind == "sharp_mip"
        for scene in range(4 if wireless else 3):
            for i in range(8):
                t = 3100 + i * 120
                state = (
                    int(scene == 1),
                    3 if scene == 1 else 0,
                    int(scene == 1),
                    0 if scene == 2 else 72,
                )
                labels = ("NAV" if scene == 1 else "BASE", "Space" if scene != 2 else "")
                if wireless:
                    _, pair, err = engine.render_mip(
                        9 if scene == 3 else 92,
                        int(scene == 1),
                        72,
                        0,
                        int(scene != 2),
                        int(scene != 1),
                        1,
                        3,
                        0 if scene == 2 else 2,
                        *state,
                        [10, 30, 44, 55, 60, 55, 44, 33, 51, 72],
                        t,
                        *labels,
                    )
                else:
                    _, pair, err = engine.render_oled(
                        *state, 8 + i, 7 + i, 0 if scene == 2 else t - 90, t, *labels
                    )
                if err:
                    raise ValueError(err)
                data.extend(pair)
    finally:
        engine.close()
    if not any(data):
        raise ValueError("All preview frames are empty")
    return data


def write_blob(folder, data):
    digest = hashlib.sha256(data).hexdigest()
    (folder / digest).write_bytes(data)
    return dict(sha256=digest, bytes=len(data))


def starter(folder):
    # Allowlist the creator tools and example. Never package a checkout, build
    # directories, local secrets, other designers' files or binaries.
    files = [
        "README.md",
        "preview.py",
        "gallery.py",
        "build.py",
        ".gitignore",
        ".github/workflows/build-preset.yml",
        ".github/pull_request_template.md",
        "preview/index.html",
        "preview/theme.css",
        "preview/designer.html",
        "sdk/oled_canvas.h",
        "sdk/oled_preset.h",
        "sdk/mip_canvas.h",
        "sdk/mip_preset.h",
        "presets/minimal_pulse/preset.json",
        "presets/minimal_pulse/oled/preset.c",
        "presets/minimal_pulse/sharp_mip/preset.c",
    ]
    with zipfile.ZipFile(folder / "display-presets.zip", "w", zipfile.ZIP_DEFLATED) as bundle:
        for name in files:
            path = ROOT / name
            if path.resolve() != path:
                raise ValueError("Links are not allowed")
            bundle.write(path, "display-presets/" + name)
    (folder / "guide.txt").write_bytes((ROOT / "README.md").read_bytes())


def site(folder, names, firmware=None, *, include_example=False):
    folder.mkdir(exist_ok=True, parents=True)
    starter(folder)
    entries, ids, links = [], set(), []
    for name in names:
        meta = read(name)
        if number(name) in ids:
            raise ValueError("Preset ID collision")
        ids.add(number(name))
        wasm = {}
        for kind, spec in meta["displays"].items():
            disp = KINDS[kind]
            path = ROOT / "presets" / name / spec["entry"]
            pixels = render(disp, path)
            wasm[disp] = base64.b64encode(preview.compile_wasm(disp, path, ROOT / "sdk")).decode()
            # The starter remains available to creators and exercises both
            # toolchains in CI. It is not a customer gallery submission.
            if firmware is None or (name == "minimal_pulse" and not include_example):
                continue
            frames = write_blob(folder, pixels)
            for board in spec["boards"]:
                model, _, snip = BOARDS[board]
                assets = {}
                release = None
                for role in (["left", "right", "peripheral"] if snip else ["wired"]):
                    (file,) = firmware.glob(f"{name}-{model}-{role}-*.uf2")
                    version = int(file.stem.split("-")[-1])
                    if release is not None and release != version:
                        raise ValueError("Different firmware releases")
                    release = version
                    raw = file.read_bytes()
                    marker = f"KDP1:{number(name):07x}:{model}:{role}:{version}"
                    if marker.encode() not in validate(raw, bool(snip), role):
                        raise ValueError("Wrong display firmware")
                    assets[role] = write_blob(folder, raw)
                entries.append(
                    dict(
                        id=name,
                        code=number(name),
                        name=meta["name"],
                        author=meta["author"]["name"],
                        github=meta["author"]["github"],
                        description=meta["description"],
                        board=model,
                        release=release,
                        preview=frames,
                        images=assets,
                    )
                )
        links.append(dict(id=name, name=meta["name"]))
        payload = dict(__KEEBART_WASM_B64__=wasm, __KEEBART_PRESET_META__=meta)
        html = preview.page_html()
        start = html.index('<script id="keebart-inline-config">')
        end = html.index("</script>", start)
        config = "".join(
            "window." + k + "=" + json.dumps(v).replace("<", r"\u003c") + ";"
            for k, v in payload.items()
        )
        html = html[:start] + "<script>" + config + html[end:]
        (folder / (name + ".html")).write_text(html)
    options = "".join(f'<option value="{i["id"]}">{h.escape(i["name"])}</option>' for i in links)
    for i in links:
        file = folder / (i["id"] + ".html")
        page = file.read_text().replace(
            "<!--gallery-options-->",
            options.replace(f'value="{i["id"]}"', f'value="{i["id"]}" selected'),
        )
        file.write_text(page)
    (folder / "index.html").write_bytes((folder / (names[0] + ".html")).read_bytes())
    (folder / "designer.html").write_text(preview.page_html("designer.html"))
    if firmware is not None:
        (folder / "unsigned.json").write_text(json.dumps(entries, indent=2))


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("folder", type=Path)
    p.add_argument("--firmware", type=Path)
    p.add_argument("--preset")
    p.add_argument(
        "--include-example",
        action="store_true",
        help="Include the SDK example for local installation tests only",
    )
    args = p.parse_args()
    site(
        args.folder,
        (
            [args.preset]
            if args.preset
            else sorted(p.name for p in (ROOT / "presets").iterdir() if p.is_dir())
        ),
        args.firmware,
        include_example=args.include_example,
    )
