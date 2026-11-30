# Build Luxxle 158.1.100.64 for Windows x64

These steps build an unsigned `luxxle.exe` and Windows mini installer. The release uses Chromium **158.0.8127.92** and Brave Core **1.100.59**. Luxxle’s version suffix is **1.100.64**.

## Get the release source

Request `LuxxleSource-158.1.100.64.zip` through the Windows source offer. It contains the Luxxle modifications, Brave Core and FFmpeg sources, a per-file manifest, third-party notices, and the Windows release build configuration. The remaining Chromium files and dependencies come from the pinned upstream revisions. [Windows source offer](../source-offers/windows-x64.txt)

## Prepare Windows

Use Windows 11 x64 with Developer Mode enabled. Install Git for Windows, PowerShell 7.4 or later, Python 3.11 or later, Node.js 26.13.1, and pnpm 11.28.11. The release build used Visual Studio 2022, the Desktop development with C++ workload, MFC/ATL, MSVC toolset 14.44.35207 and Windows SDK 10.0.28000.0. Include the SDK Debugging Tools. Allow space for the checkout and keep at least 120 GiB free for the build after syncing. Use a short NTFS path with no spaces or directory junctions.

Run the following blocks in one PowerShell session. Adjust the ZIP location and choose a new build directory. The examples stop if a command fails.

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$bundle = (Resolve-Path "$env:USERPROFILE\Downloads\LuxxleSource-158.1.100.64.zip").Path
$expected = '5b6022f8a4453164274f66958bcfa8e59c8002baa94da3ee6c104858f097a51d'
if ((Get-FileHash -Algorithm SHA256 $bundle).Hash -ne $expected) { throw 'Source archive checksum mismatch' }

$root = 'C:\lx-158'
if (Test-Path -LiteralPath $root) { throw "Choose a new build directory. $root already exists." }
New-Item -ItemType Directory -Path $root | Out-Null
Set-Location $root
$env:DEPOT_TOOLS_WIN_TOOLCHAIN = '0'
$env:GIT_CONFIG_COUNT = '2'
$env:GIT_CONFIG_KEY_0 = 'core.autocrlf'
$env:GIT_CONFIG_VALUE_0 = 'false'
$env:GIT_CONFIG_KEY_1 = 'core.longpaths'
$env:GIT_CONFIG_VALUE_1 = 'true'
```

## Restore the pinned source

Clone the two base repositories, then extract the release’s dependency definitions before the first sync. The Windows x64 definition skips an unused x86 updater fixture.

```powershell
git clone --branch 158.0.8127.92 --single-branch https://chromium.googlesource.com/chromium/src.git src
git clone --branch v1.100.59 --single-branch https://github.com/brave/brave-core.git src/brave
tar -xf $bundle .gclient SOURCE-MANIFEST.json build-config src/DEPS src/brave/DEPS

$depot = "$root\src\brave\vendor\depot_tools"
git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git $depot
git -C $depot checkout --detach c5d6eef1cc00425dea5b149cefe7068455ee4f56
$env:DEPOT_TOOLS_UPDATE = '0'
$env:PATH = "$depot;$env:PATH"
& "$depot\cipd_bin_setup.bat"
& "$depot\bootstrap\win_tools.bat"
gclient sync --nohooks --noprehooks --jobs=4

$manifest = Get-Content -Raw SOURCE-MANIFEST.json | ConvertFrom-Json
foreach ($repo in $manifest.repositories) {
    $path = Join-Path "$root\src" $repo.path
    if ((git -C $path rev-parse HEAD) -ne $repo.revision) {
        throw "Unexpected Git revision in $path. Expected $($repo.revision)."
    }
}
tar -xf $bundle --exclude 'src/brave/node_modules/*' src
```

The archive contains Brave’s Chromium patch results and records zero file deletions for this version. Apply the overlay once. Running Brave’s general-purpose sync or patch command afterward can replace those files.

## Install dependencies and generate the build

pnpm installs the JavaScript packages from the release lockfile. The ZIP includes source copies of three of those packages under `src/brave/node_modules/@brave`. The extraction command above leaves that directory to pnpm so it can create its package links. The gclient hooks install compiler tools and prepare generated build inputs.

```powershell
Set-Location "$root\src\brave"
Set-Content -LiteralPath .env -Encoding ascii -Value 'is_brave_origin_branded=true'
pnpm install --frozen-lockfile
Set-Location $root
gclient runhooks

Set-Location "$root\src"
$env:PATH = "$root\src\third_party\rust-toolchain\bin;$env:PATH"
foreach ($name in 'CLAUDECODE', 'CLAUDE_CODE', 'CLAUDE_CODE_ENTRYPOINT', 'CLAUDECODE_VERSION') {
    Remove-Item "Env:$name" -ErrorAction SilentlyContinue
}
python3 build/util/lastchange.py -o build/util/LASTCHANGE
python3 build/util/lastchange.py --minibranch-out build/util/MINIBRANCH
python3 brave/build/util/version.py update chrome/VERSION --brave-version 1.100.64
python3 brave/build/util/version.py gen chrome/VERSION

Set-Location "$root\src\brave"
@'
import config from './build/commands/lib/config.ts'
import branding from './build/commands/lib/branding.js'
import util from './build/commands/lib/util.ts'
config.buildConfig = 'Release'
config.update({ channel: 'release', target_os: 'win', target_arch: 'x64' })
util.touchOverriddenFiles()
branding.update()
'@ | node --input-type=module

Set-Location "$root\src"
New-Item -ItemType Directory -Force out/LuxxleRelease | Out-Null
Copy-Item "$root\build-config\args.gn", "$root\build-config\args_generated.gni" out/LuxxleRelease/
gn gen out/LuxxleRelease
autoninja -j 4 -C out/LuxxleRelease brave mini_installer
```

## Run the browser

Check the executable’s product version, then launch it with a separate profile. The mini installer is at `src/out/LuxxleRelease/mini_installer.exe`. Luxxle signs its distributed installer separately.

```powershell
(Get-Item .\out\LuxxleRelease\luxxle.exe).VersionInfo.ProductVersion
& .\out\LuxxleRelease\luxxle.exe "--user-data-dir=$root\test-profile" --no-first-run --enable-features=BraveOrigin
```

The expected product version is `158.1.100.64`. The release build log records a successful compilation from the prepared checkout. These clean-checkout instructions have been checked against that build record and the archive. A fresh build from the archive has yet to be independently verified.
