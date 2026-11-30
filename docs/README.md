# Luxxle Browser developer guide

Build the developer browser from a public Git clone on Windows x64 or an Apple silicon Mac. The platform guides cover prerequisites, the first build, and running the browser with its own test profile. [Source revisions](../source-overlay.json) · [Artwork and licenses](../licenses/ARTWORK.md)

## Build and run

| Platform | Output | Instructions |
| --- | --- | --- |
| Windows x64 | `luxxle.exe` | [Prepare, build and run on Windows](windows.md) |
| macOS on Apple silicon | `Luxxle.app` | [Prepare, build and run on Mac](macos.md) |

For the historical signed **158.1.100.64** browser, the release page carries the original platform guides, source offers, signed download links and checksums. [Release 158.1.100.64](https://github.com/luxxle/luxxle-browser/releases/tag/v158.1.100.64)

## Browse the source

| Area | What to open |
| --- | --- |
| New-tab page | Follow the connection between the page and the browser’s search handler in the [WebUI controller](../src/brave/browser/ui/webui/luxxle_new_tab/luxxle_new_tab_ui.cc). |
| Search | Inspect [default engine selection](../src/components/search_engines/default_search_manager.cc) and [search-box suggestions](../src/chrome/browser/ui/webui/cr_components/searchbox/searchbox_handler.cc). |
| Shields | Inspect the Luxxle changes to Shields alongside the upstream implementation. [Luxxle overlay](../src/brave/components/brave_shields/) · [Pinned Brave Shields source](https://github.com/brave/brave-core/tree/80c75da68097f674d782368eae87463b89d1720e/components/brave_shields) |
| Profile import | Follow import requests through the [browser process](../src/brave/browser/importer/) and [utility process](../src/brave/utility/importer/). |
| Release identity | Compare the product version and upstream versions in the [release record](../src/luxxle/windows_release.json). |

## Troubleshooting the build

- **A revision check fails.** Compare the named repository with `source-overlay.json`. When switching between different upstream versions, initialize a new work directory for that version. [Source revisions](../source-overlay.json)
- **Windows cannot find Cargo.** Finish the dependency hooks with the documented initialization command. The build uses the checkout’s Rust toolchain. [Windows build commands](windows.md#clone-and-build)
- **The Mac SDK or architecture check fails.** Run `uname -m` in a native arm64 terminal. Set `DEVELOPER_DIR` to the Xcode installation’s `Contents/Developer` directory and confirm that `xcrun --sdk macosx --show-sdk-path` returns an SDK path. [Prepare the Mac](macos.md#prepare-the-mac)
