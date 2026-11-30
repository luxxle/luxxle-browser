# Build Luxxle 158.1.100.64 for macOS on Apple silicon

Use an Apple silicon Mac, a native arm64 terminal, Xcode 27.2, Git, Python 3.11 or later, Node.js 26.13.1 and pnpm 11.28.11. The build uses Apple’s macOS SDK, Brave Core 1.100.59, and Chromium 158.0.8127.92. Select your Xcode installation by setting `DEVELOPER_DIR` to its `Contents/Developer` directory.

## Get the release source

Request the **macOS arm64** source package for **158.1.100.64**. It contains `mac-native-source.zip`, `mac-source-delta.zip`, the shared desktop source, the source offer, and the release’s `BUILDING.txt`. Keep these archives together. The native package includes the Mac build scripts, public update key, configuration and exact platform changes. [Mac source offer](../source-offers/macos-arm64.txt)

## Prepare the checkout

Run these commands in one terminal session. Set `package` to the absolute path of the source ZIP you received. Choose a new work directory on a volume with room for a full Chromium checkout and build.

```bash
set -eu
package="/absolute/path/to/LuxxleSource-mac-arm64-158.1.100.64.zip"
work="$HOME/Developer/luxxle-158.1.100.64"
test -f "$package"
test "$(uname -m)" = arm64
xcrun --sdk macosx --show-sdk-path
mkdir -p "$(dirname "$work")"
mkdir "$work"
cd "$work"
mkdir inputs native src
unzip -q "$package" -d inputs
unzip -q inputs/mac-native-source.zip -d native
cp native/mac-build/.gclient .gclient
git clone --branch v1.100.59 --depth=1 https://github.com/brave/brave-core.git src/brave
test "$(git -C src/brave rev-parse HEAD)" = 80c75da68097f674d782368eae87463b89d1720e
cd src/brave
cat > .env <<'EOF'
is_brave_origin_branded=true
projects_chrome_custom_vars_checkout_clangd=false
projects_chrome_custom_vars_checkout_clang_coverage_tools=false
projects_chrome_custom_vars_checkout_pgo_profiles=false
EOF
pnpm install --frozen-lockfile
pnpm run init --no-history --target_os mac --target_arch arm64
```

## Restore the Mac source and build

The shared delta applies to the pinned checkout after Brave’s patches. The native overlay adds the Mac files used to produce this version. The restore script validates the repository revisions and file hashes.

```bash
cd "$work/src"
python3 brave/build/util/version.py update chrome/VERSION --brave-version 1.100.64
python3 "$work/native/mac/restore_source.py" --source "$work/src" \
  --archive "$work/inputs/mac-source-delta.zip"
cp -R "$work/native/native/src/." "$work/src/"
bash "$work/native/mac/build.sh" "$work/src"
```

The script sets the Origin branding, generates the native version metadata, builds the app with signing skipped, and verifies its bundle ID and architecture. The public update key is included with the build inputs.

```bash
app="$work/src/out/LuxxleMac-arm64/Luxxle.app"
/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$app/Contents/Info.plist"
open -n "$app" --args "--user-data-dir=$work/test-profile" --no-first-run
```

The expected version is `158.1.100.64`. Luxxle’s distributed DMG also goes through Developer ID signing and notarization. The commands above build a local app. They were checked against the release materials and have yet to be rerun end to end from a fresh source package.
