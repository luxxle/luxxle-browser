"""Compile the Luxxle app and document icons used by the Mac bundle."""

import filecmp
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


def write_manifest(asset, **contents):
    asset.mkdir(parents=True, exist_ok=True)
    (asset / "Contents.json").write_text(
        json.dumps({**contents, "info": {"author": "xcode", "version": 1}}),
        encoding="utf-8",
    )


def prepare_icons(src, work):
    theme = src / "brave/app/theme/brave_origin"
    logo = src / "brave/ui/webui/resources/luxxle_icons/luxxle-logo-circle.svg"
    catalog = work / "Assets.xcassets"
    app_icons = catalog / "AppIcon.appiconset"
    iconset = work / "Luxxle.iconset"
    iconset.mkdir()
    write_manifest(catalog)
    app_icons.mkdir()
    # Icon is the document badge referenced by chrome/app/app-Info.plist.
    badge = catalog / "Icon.imageset"
    write_manifest(badge, images=[{"idiom": "universal", "filename": "mark.svg"}],
                   properties={"preserves-vector-representation": True})
    shutil.copyfile(logo, badge / "mark.svg")

    master = work / "mark.png"
    raster = subprocess.run(["sips", "-s", "format", "png", "-z", "1024", "1024",
                             str(logo), "--out", str(master)], capture_output=True)
    if raster.returncode or not master.is_file():
        master = theme / "product_logo_256.png"

    entries = []
    for size in (16, 32, 128, 256, 512):
        for scale in (1, 2):
            pixels = str(size * scale)
            filename = f"mark_{pixels}.png"
            png = app_icons / filename
            if not png.exists():
                subprocess.run(["sips", "-z", pixels, pixels, str(master),
                                "--out", str(png)], check=True, stdout=subprocess.DEVNULL)
            suffix = "@2x" if scale == 2 else ""
            shutil.copyfile(png, iconset / f"icon_{size}x{size}{suffix}.png")
            entries.append({"idiom": "mac", "size": f"{size}x{size}",
                            "scale": f"{scale}x", "filename": filename})
    write_manifest(app_icons, images=entries)

    sdk = (src / "build/config/mac/mac_sdk.gni").read_text(encoding="utf-8")
    deployment = re.search(r'^\s*mac_deployment_target\s*=\s*"([\d.]+)"', sdk, re.M)
    if not deployment:
        raise ValueError("Missing Chromium macOS deployment target")
    subprocess.run(["xcrun", "actool", "--platform", "macosx", "--target-device", "mac",
                    "--minimum-deployment-target", deployment[1], "--app-icon", "AppIcon",
                    "--output-partial-info-plist", str(work / "icon.plist"),
                    "--compile", str(work), str(catalog)], check=True)
    subprocess.run(["iconutil", "-c", "icns", "-o", str(work / "app.icns"), str(iconset)],
                   check=True)
    for name in ("Assets.car", "app.icns"):
        generated = work / name
        destination = theme / "mac" / name
        if not destination.is_file() or not filecmp.cmp(generated, destination, shallow=False):
            shutil.copyfile(generated, destination)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="luxxle-mac-icons-") as scratch:
        prepare_icons(Path(sys.argv[1]).resolve(), Path(scratch))
