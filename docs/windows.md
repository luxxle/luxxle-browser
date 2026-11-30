# Build Luxxle for Windows x64

The public developer build uses Luxxle's source overlay, redistributable artwork, and the public Brave Core and Chromium revisions pinned in this repository. It produces an unsigned browser executable with application updates disabled. [Source revisions](../source-overlay.json)

## Prepare Windows

Use Windows 11 x64 with Developer Mode enabled. Install Git for Windows, Python 3.11 or newer, Node.js 26.13.1 (or a later 26.x release) and pnpm 11.28.11. Brave's build tools require the Visual Studio C++ desktop workload, ATL/MFC, and the Windows SDK with Debugging Tools. The source baseline used Visual Studio 2022, MSVC 14.44.35207, and SDK 10.0.28000.0. [Upstream build prerequisites](https://github.com/brave/brave-core/tree/v1.100.59#install-prerequisites)

Use short, writable NTFS paths without spaces or junctions. A full Chromium checkout and native build use hundreds of GB. Allow at least 120 GiB for build output after fetching dependencies.

## Clone and build

Run these commands in PowerShell. Choose new directories for the clone and workspace. Initializing downloads the pinned upstream code, dependencies and toolchains and applies Brave's Chromium patches.

```powershell
git clone https://github.com/luxxle/luxxle-browser.git C:\lx
Set-Location C:\lx
python build.py init --work-dir C:\lx-work
python build.py build --work-dir C:\lx-work
```

The build copies the public source overlay, generates the Luxxle version and GN configuration, then compiles the `brave` target using up to four local workers. It checks the product version of the resulting `C:\lx-work\src\out\LuxxleDeveloper\luxxle.exe`. The initial build can take hours.

## Run and develop

Launch with a separate developer profile.

```powershell
& C:\lx-work\src\out\LuxxleDeveloper\luxxle.exe --user-data-dir=C:\lx-work\developer-profile --no-first-run --enable-features=BraveOrigin
```

Edit the public files under `C:\lx\src` or `C:\lx\platform\windows\src`. Stage newly created overlay files with `git add`. Run the same `build.py build` command again for an incremental build. The workspace is generated, and each build refreshes its managed files from the public clone.

For a configure-only check, run `python build.py configure --work-dir C:\lx-work`. When switching to a release with different pinned upstream revisions, initialize a new workspace. The historical release tag also preserves the original instructions for rebuilding the distributed 158.1.100.64 package. [Historical release guide](https://github.com/luxxle/luxxle-browser/blob/v158.1.100.64/docs/windows.md)

To reuse an independently initialized, disposable Brave checkout at the exact upstream revisions, run `python build.py init --prepared --work-dir C:\lx-work`. This verifies the revisions, patches and installed tools before managing its source files. Keep custom signing or service configuration in a separate checkout.
