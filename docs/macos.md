# Build Luxxle for macOS on Apple silicon

The public developer build uses the shared Luxxle source and its Mac-specific overlay, including redistributable artwork. It produces a local arm64 application with Developer ID signing, notarization, and the production application updater disabled. [Source revisions](../source-overlay.json)

## Prepare the Mac

Use an Apple silicon Mac, a native arm64 terminal, the full Xcode 27.2 installation with its macOS SDK, Git, Python 3.11 or newer, Node.js 26.13.1 (or a later 26.x release), and pnpm 11.28.11. Set `DEVELOPER_DIR` to your selected Xcode application's `Contents/Developer` directory if needed. Allow hundreds of GB of space for the Chromium checkout and build. [Upstream build prerequisites](https://github.com/brave/brave-core/tree/v1.100.59#install-prerequisites)

```bash
uname -m
xcrun --sdk macosx --show-sdk-path
```

The architecture should read `arm64` and the SDK command should print a path inside Xcode.

## Clone and build

Choose new directories for the public clone and build workspace. The first command sequence fetches the pinned public Brave source, initializes Chromium and dependencies, and runs the toolchain hooks.

```bash
mkdir -p "$HOME/Developer"
cd "$HOME/Developer"
git clone https://github.com/luxxle/luxxle-browser.git
cd luxxle-browser
python3 build.py init --work-dir "$HOME/Developer/luxxle-work"
python3 build.py build --work-dir "$HOME/Developer/luxxle-work"
```

The build applies the shared and Mac-specific source, generates the app icons with Xcode tools, and compiles using up to four local workers. It verifies the app's version and arm64 architecture. The first native build can take hours.

## Run and develop

Launch using a separate developer profile.

```bash
work="$HOME/Developer/luxxle-work"
open -n "$work/src/out/LuxxleDeveloper/Luxxle.app" --args \
  "--user-data-dir=$work/developer-profile" --no-first-run --enable-features=BraveOrigin
```

Make edits in the public clone under `src/` or `platform/mac/src/`. Stage newly created overlay files with `git add`, then rerun the build command. The workspace is generated, and each build refreshes its managed files from the public clone.

For a configure-only check, run `python3 build.py configure --work-dir "$HOME/Developer/luxxle-work"`. When switching to a release with different pinned upstream revisions, initialize a new workspace. The historical release tag preserves the original build guide for the distributed 158.1.100.64 app. [Historical release guide](https://github.com/luxxle/luxxle-browser/blob/v158.1.100.64/docs/macos.md)

To reuse an independently initialized, disposable Brave checkout at the exact upstream revisions, run `python3 build.py init --prepared --work-dir "$HOME/Developer/luxxle-work"`. This verifies the revisions, patches and installed tools before managing its source files. Keep custom signing or service configuration in a separate checkout.
