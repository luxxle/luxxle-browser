# Luxxle Browser developer guide

Find the four-part version in **Settings → About Luxxle**. For **158.1.100.64**, use the guides below with the corresponding source package for your platform. The GitHub release includes selected source files for inspection, the upstream revisions, and checksums for the distributed installers. [Release 158.1.100.64](https://github.com/luxxle/luxxle-browser/releases/tag/v158.1.100.64)

## Build and run

| Platform | What the local build produces | Complete source | Instructions |
| --- | --- | --- | --- |
| Windows x64 | Unsigned `luxxle.exe` and `mini_installer.exe` | [Windows source offer](../source-offers/windows-x64.txt) | [Prepare, build and run on Windows](windows.md) |
| macOS on Apple silicon | A local `Luxxle.app` with signing skipped | [Mac source offer](../source-offers/macos-arm64.txt) | [Prepare, build and run on Mac](macos.md) |

Both guides use a separate test profile and explain how to check the resulting product version. They have been checked against the release materials. Independent builds from fresh source packages remain unverified.

## Browse the source

| Area | What to open |
| --- | --- |
| New-tab page | Follow the connection between the page and the browser’s search handler in the [WebUI controller](../src/brave/browser/ui/webui/luxxle_new_tab/luxxle_new_tab_ui.cc). |
| Search | Inspect [default engine selection](../src/components/search_engines/default_search_manager.cc) and [search-box suggestions](../src/chrome/browser/ui/webui/cr_components/searchbox/searchbox_handler.cc). |
| Shields | Trace [ad blocking](../src/luxxle/components/shields/) and [cosmetic filtering](../src/luxxle/components/cosmetic_filters/). |
| Profile import | Follow import requests through the [browser process](../src/brave/browser/importer/) and [utility process](../src/brave/utility/importer/). |
| Release identity | Compare the product version and upstream versions in the [release record](../src/luxxle/windows_release.json). |

## Troubleshooting the build

- **Windows reports an unexpected Git revision.** Check the named repository against `SOURCE-MANIFEST.json`. The release’s dependency definitions must be extracted before the first sync. Apply the source overlay after all revisions match. [Restore the pinned source](windows.md#restore-the-pinned-source)
- **Windows cannot find Cargo during generation or compilation.** Run the dependency hooks and put the checkout’s `src/third_party/rust-toolchain/bin` on `PATH` before running `gn gen`. [Install dependencies and generate the build](windows.md#install-dependencies-and-generate-the-build)
- **The Mac SDK or architecture check fails.** Run `uname -m` in a native arm64 terminal. Set `DEVELOPER_DIR` to the full Xcode 27.2 installation’s `Contents/Developer` directory and confirm that `xcrun --sdk macosx --show-sdk-path` returns an SDK path. [Prepare the Mac checkout](macos.md#prepare-the-checkout)
