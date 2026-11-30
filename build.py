#!/usr/bin/env python3
"""Prepare and build the public Luxxle desktop source."""

import argparse
import contextlib
import filecmp
import json
import os
from pathlib import Path
import platform
import plistlib
import re
import shutil
import subprocess
import sys
import tempfile


PROJECT = Path(__file__).resolve().parent
PIN_FILE = PROJECT / "source-overlay.json"
VERSION_FILE = PROJECT / "src/luxxle/windows_release.json"
BRAVE_URL = "https://github.com/brave/brave-core.git"
OUTPUT_NAME = "LuxxleDeveloper"


def run(args, cwd, *, capture=False):
    command = [str(value) for value in args]
    tool = shutil.which(command[0])
    if not tool:
        raise ValueError(f"Required command is missing from PATH: {command[0]}")
    command[0] = tool
    if not capture:
        print(f"[{cwd}] {' '.join(command)}", flush=True)
    return subprocess.run(command, cwd=cwd, check=True,
                          stdout=subprocess.PIPE if capture else None).stdout


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def write_json(path, value):
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", newline="\n",
                                     dir=path.parent, delete=False) as output:
        json.dump(value, output)
        output.write("\n")
    os.replace(output.name, path)


@contextlib.contextmanager
def workspace_lock(state):
    with (state / "lock").open("a+b") as handle:
        handle.seek(0)
        try:
            if os.name == "nt":
                import msvcrt
                msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise ValueError(f"Another build command is using {state.parent}") from error
        yield


def platform_name():
    if sys.platform == "win32" and platform.machine().lower() in {"amd64", "x86_64"}:
        return "windows"
    if sys.platform == "darwin" and platform.machine() == "arm64":
        return "mac"
    raise ValueError("Use 64-bit Windows on x86-64 or a native Apple silicon Mac terminal.")


def set_environment(src, system):
    for key in ("CLAUDECODE", "CLAUDE_CODE", "CLAUDE_CODE_ENTRYPOINT", "CLAUDECODE_VERSION"):
        os.environ.pop(key, None)
    settings = {"core.autocrlf": "false", "core.longpaths": "true"}
    count = int(os.environ.get("GIT_CONFIG_COUNT", "0"))
    for key, value in settings.items():
        os.environ[f"GIT_CONFIG_KEY_{count}"] = key
        os.environ[f"GIT_CONFIG_VALUE_{count}"] = value
        count += 1
    os.environ["GIT_CONFIG_COUNT"] = str(count)
    if system == "windows":
        os.environ["DEPOT_TOOLS_WIN_TOOLCHAIN"] = "0"
    os.environ["DEPOT_TOOLS_COLLECT_METRICS"] = "0"
    os.environ["SISO_LIMITS"] = "local=4"
    os.environ["PATH"] = os.pathsep.join([str(src / "third_party/rust-toolchain/bin"),
                                         str(src / "brave/vendor/depot_tools"), os.environ["PATH"]])


def check_revisions(src, pins, system):
    revisions = pins["repositories"] | pins["platformRepositories"][system]
    for name, expected in revisions.items():
        repo = (src / name).resolve(strict=True)
        top = Path(os.fsdecode(run(["git", "rev-parse", "--show-toplevel"], repo,
                                   capture=True).strip())).resolve()
        head = run(["git", "rev-parse", "HEAD"], repo, capture=True).decode().strip()
        if top != repo or head != expected:
            raise ValueError(f"Expected {name} at {expected}; found {head} in {top}.")


def check_tools():
    for tool, minimum, maximum in (("node", (26, 13, 1), (27, 0, 0)),
                                   ("pnpm", (11, 28, 11), None)):
        raw = run([tool, "--version"], PROJECT, capture=True).decode().strip()
        match = re.fullmatch(r"v?(\d+)\.(\d+)\.(\d+)", raw)
        version = tuple(map(int, match.groups())) if match else ()
        if version < minimum or (maximum and version >= maximum):
            raise ValueError(f"Unsupported {tool} version {raw}. See the platform build guide.")


def public_config(brave, system):
    config = [
        "is_brave_origin_branded=true",
        "use_brave_hermetic_toolchain=false",
        "projects_chrome_revision=" + read_json(PIN_FILE)["repositories"]["."],
        "projects_chrome_custom_vars_checkout_clangd=false",
        "projects_chrome_custom_vars_checkout_clang_coverage_tools=false",
        "projects_chrome_custom_vars_checkout_pgo_profiles=false",
    ]
    if system == "windows":
        # x64 builds do not use the Google Chrome x86 updater test fixture.
        config.append('projects_chrome_custom_deps={"src/third_party/updater/chrome_win_x86/cipd":null}')
    path = brave / ".env"
    desired = "\n".join(config) + "\n"
    if path.exists():
        current = path.read_text(encoding="utf-8-sig")
        if current == desired:
            return
        active = {line.strip() for line in current.splitlines()
                  if line.strip() and not line.lstrip().startswith("#")}
        if not active.issubset(config):
            raise ValueError("This Brave checkout contains a custom .env. Use a clean developer workspace.")
    path.write_text(desired, encoding="utf-8", newline="\n")


def check_prepared(src, pins, system):
    check_revisions(src, pins, system)
    if (src / "luxxle/windows_release.json").exists():
        raise ValueError("--prepared accepts a stock Brave checkout before any Luxxle overlay.")
    rustc = "rustc.exe" if system == "windows" else "rustc"
    if not (src / "brave/node_modules").is_dir() or not (src / "third_party/rust-toolchain/bin" / rustc).is_file():
        raise ValueError("--prepared requires a Brave checkout with pnpm init and its hooks complete.")
    if 'import("//brave/browser/sources.gni")' not in (src / "chrome/BUILD.gn").read_text(encoding="utf-8"):
        raise ValueError("Initialize the checkout with Brave's Chromium patches before using --prepared.")


def initialize(work, state, system, pins, release, prepared):
    src = work / "src"
    brave = src / "brave"
    ready = state / "ready.json"
    if ready.is_file():
        if read_json(ready) != pins:
            raise ValueError("The pinned upstream versions have changed. Initialize a new work directory.")
        check_revisions(src, pins, system)
        return
    if prepared:
        check_prepared(src, pins, system)
        public_config(brave, system)
    else:
        brave.parent.mkdir(parents=True, exist_ok=True)
        if not (brave / ".git").exists():
            run(["git", "clone", "--depth=1", "--branch", "v" + release["upstream"]["brave"],
                 BRAVE_URL, brave], work)
        actual = run(["git", "rev-parse", "HEAD"], brave, capture=True).decode().strip()
        if actual != pins["repositories"]["brave"]:
            raise ValueError("Unexpected Brave Core checkout. Use a fresh work directory.")
        public_config(brave, system)
        target, arch = ("win", "x64") if system == "windows" else ("mac", "arm64")
        run(["pnpm", "run", "init", "--no-history", "--target_os", target, "--target_arch", arch], brave)
        check_revisions(src, pins, system)
    write_json(ready, pins)


def source_files(system):
    files = {}
    for layer in ("src/", f"platform/{system}/src/"):
        listing = run(["git", "ls-files", "--stage", "-z", "--", layer], PROJECT, capture=True)
        for entry in filter(None, listing.split(b"\0")):
            index, name = entry.split(b"\t", 1)
            mode, _, stage = index.split()
            path = os.fsdecode(name)
            source = PROJECT / path
            if stage != b"0" or mode not in {b"100644", b"100755"} or source.is_symlink():
                raise ValueError(f"Resolve the non-regular or conflicted source entry: {path}")
            if source.is_file():
                files[path.removeprefix(layer)] = (source, int(mode[-3:], 8))
    if not files or "luxxle/windows_release.json" not in files:
        raise ValueError("The public source overlay is missing from this clone.")
    return files


def apply_overlay(src, state, system, deletions):
    files = source_files(system)
    for name in deletions:
        if name in files:
            raise ValueError(f"Conflicting source overlay entry: {name}")
        files[name] = None
    manifest = state / "originals.json"
    originals = read_json(manifest) if manifest.is_file() else {}
    all_names = originals.keys() | files.keys()
    for name in sorted(all_names):
        dest = src / name
        if not dest.is_relative_to(src) or dest.resolve() != dest:
            raise ValueError(f"Source overlay path leaves the checkout: {name}")
        if name not in originals:
            originals[name] = dest.is_file()
            if originals[name]:
                backup = state / "originals" / name
                backup.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(dest, backup)
    # Record pristine files before the first replacement, including during interrupted builds.
    write_json(manifest, originals)
    changed = 0
    for name in sorted(all_names):
        dest = src / name
        item = files.get(name)
        if name not in files and originals[name]:
            backup = state / "originals" / name
            item = (backup, backup.stat().st_mode & 0o777)
        if item is None:
            if dest.exists():
                dest.unlink()
                changed += 1
            continue
        source, mode = item
        if not dest.is_file() or not filecmp.cmp(source, dest, shallow=False):
            dest.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False) as output:
                with source.open("rb") as inp:
                    shutil.copyfileobj(inp, output)
            os.replace(output.name, dest)
            changed += 1
        if os.name != "nt" and dest.stat().st_mode & 0o777 != mode:
            dest.chmod(mode)
    write_json(manifest, {name: originals[name] for name in files})
    print(f"Applied {changed} changes from {len(files)} public source entries.", flush=True)


def write_source_revision(src):
    revision = run(["git", "rev-parse", "--verify", "HEAD^{commit}"], PROJECT,
                   capture=True).decode("ascii").strip()
    if not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("Expected the public source checkout's full Git revision.")
    header = src / "brave/browser/ui/webui/settings/luxxle_developer_source.h"
    contents = (
        "// Generated by Luxxle's public build.py.\n"
        "#pragma once\n\n"
        "namespace settings {\n"
        "inline constexpr char16_t kLuxxleDeveloperSourceUrl[] =\n"
        f'    u"https://github.com/luxxle/luxxle-browser/tree/{revision}";\n'
        "}  // namespace settings\n"
    ).encode("ascii")
    if not header.is_file() or header.read_bytes() != contents:
        with tempfile.NamedTemporaryFile(dir=header.parent, delete=False) as output:
            output.write(contents)
        os.replace(output.name, header)


def compile_browser(src, system, release, configure_only):
    write_source_revision(src)
    brave = src / "brave"
    product = release["productVersion"].split(".", 1)[1]
    run([sys.executable, "build/util/lastchange.py", "-o", "build/util/LASTCHANGE"], src)
    run([sys.executable, "build/util/lastchange.py", "--minibranch-out", "build/util/MINIBRANCH"], src)
    run([sys.executable, "brave/build/util/version.py", "update", "chrome/VERSION",
         "--brave-version", product], src)
    run([sys.executable, "brave/build/util/version.py", "gen", "chrome/VERSION"], src)
    flags = ["concurrent_links:1", "chrome_pgo_phase:0", "use_thin_lto:false", "symbol_level:0",
             "enable_updater:false", "enable_update_notifications:false",
             "enable_web_discovery:false", "enable_web_discovery_native:false"]
    if system == "mac":
        run([sys.executable, PROJECT / "tools/prepare_mac_icons.py", src], src)
        flags.extend(["use_system_xcode:true", "enable_dsyms:false", "enable_sparkle:false"])
    else:
        flags.append("use_prebuilt_omaha4:false")
    target, arch = ("win", "x64") if system == "windows" else ("mac", "arm64")
    args = ["pnpm", "run", "build", "Release", "-C", str(src / "out" / OUTPUT_NAME),
            "--channel", "release", "--target_os", target, "--target_arch", arch,
            "--skip_signing", "--use_remoteexec=false", "--ninja", "j:4", "--ninja", "local_jobs=4",
            "--target", "build.ninja" if configure_only else "brave"]
    for flag in flags:
        args.extend(["--gn", flag])
    run(args, brave)
    if not configure_only:
        product_path = src / "out" / OUTPUT_NAME / ("luxxle.exe" if system == "windows" else "Luxxle.app")
        if not product_path.exists():
            raise ValueError(f"The build completed without the expected product: {product_path}")
        if system == "mac":
            with (product_path / "Contents/Info.plist").open("rb") as plist:
                identity = plistlib.load(plist)
            version = identity["CFBundleShortVersionString"]
            run(["xcrun", "lipo", product_path / "Contents/MacOS" / identity["CFBundleExecutable"],
                 "-verify_arch", "arm64"], src)
        else:
            version = run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command",
                           "(Get-Item -LiteralPath 'luxxle.exe').VersionInfo.ProductVersion"],
                          product_path.parent, capture=True).decode().strip()
        if version != release["productVersion"]:
            raise ValueError(f"Unexpected built product version: {version}")
        print(f"Built Luxxle {version} at {product_path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("init", "configure", "build"))
    parser.add_argument("--work-dir", type=Path, default=PROJECT.with_name(PROJECT.name + "-work"),
                        help="dedicated build workspace (default: a sibling directory named <clone>-work)")
    parser.add_argument("--prepared", action="store_true",
                        help="adopt a disposable pinned Brave checkout already initialized with the public hooks")
    args = parser.parse_args()
    system = platform_name()
    work = args.work_dir.expanduser().resolve()
    if work.is_relative_to(PROJECT) or PROJECT.is_relative_to(work):
        parser.error("Choose a dedicated work directory separate from the public source repository.")
    if args.prepared and args.command != "init":
        parser.error("--prepared applies only to init.")
    if system == "windows" and " " in str(work):
        parser.error("Use a short Windows build path without spaces.")
    state = work / ".luxxle-developer"
    src = work / "src"
    set_environment(src, system)
    check_tools()
    pins, release = read_json(PIN_FILE), read_json(VERSION_FILE)
    if not state.is_dir():
        if args.command != "init":
            parser.error("Run init for this work directory first.")
        if work.exists() and any(work.iterdir()) and not args.prepared:
            parser.error("Use an empty work directory, or --prepared for a disposable pinned Brave checkout.")
        if args.prepared:
            check_prepared(src, pins, system)
        state.mkdir(parents=True)
        write_json(state / "workspace.json", {"prepared": args.prepared, "platform": system})
    with workspace_lock(state):
        owner = read_json(state / "workspace.json")
        if owner["platform"] != system:
            parser.error("This work directory belongs to a different platform.")
        if args.command == "init":
            if args.prepared and not owner["prepared"]:
                parser.error("This work directory is already managed by init.")
            initialize(work, state, system, pins, release, owner["prepared"])
            print(f"Ready to build in {work}.")
            return
        if not (state / "ready.json").is_file() or read_json(state / "ready.json") != pins:
            parser.error("Initialize the pinned upstream checkout before building.")
        check_revisions(src, pins, system)
        public_config(src / "brave", system)
        apply_overlay(src, state, system, pins["deletions"])
        compile_browser(src, system, release, args.command == "configure")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f"Luxxle build failed: {error}")
