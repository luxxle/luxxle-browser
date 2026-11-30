# Luxxle Browser

Luxxle is a desktop browser built on Brave Origin and Chromium. It uses Luxxle Search, a custom new-tab page, and Brave Shields. This repository publishes browser source and build guides for the Windows x64 and macOS Apple silicon editions.

To install Luxxle, choose your platform on the browser download page. To see what changed between desktop versions, read the changelog. [Download Luxxle](https://luxxle.com/browser) · [Desktop changelog](CHANGELOG_DESKTOP.md) · [Developer guide and troubleshooting](docs/README.md) · [Contributing](CONTRIBUTING.md)

## Build from source

Start with the four-part version shown in **Settings → About Luxxle**. Choose the matching release and platform. The guide starts with the complete source package available through that platform’s source offer. [Browse releases](https://github.com/luxxle/luxxle-browser/releases)

| Luxxle version | Platform | Build instructions | Get the complete source |
| --- | --- | --- | --- |
| 158.1.100.64 | Windows x64 | [Windows build guide](docs/windows.md) | [Windows source offer](source-offers/windows-x64.txt) |
| 158.1.100.64 | macOS Apple silicon | [Mac build guide](docs/macos.md) | [Mac source offer](source-offers/macos-arm64.txt) |

For either platform, email **info@luxxle.com** with the subject **Luxxle source request - 158.1.100.64** and include your platform. Luxxle supplies the corresponding source and build materials electronically, free of charge.

## Source for 158.1.100.64

The release tag preserves selected Windows source files in their original checkout locations. You can inspect how the new-tab page connects to the browser, how Luxxle Search is registered, and how browser protections are implemented. [New-tab controller](src/brave/browser/ui/webui/luxxle_new_tab/) · [Search engines](src/brave/components/search_engines/) · [Shields](src/luxxle/components/shields/)

Since that release, the desktop About page has been updated in source to open these build instructions and the GitHub release matching the browser’s full version. [About page implementation](src/brave/browser/ui/webui/settings/brave_settings_localized_strings_provider.cc)

GitHub’s ZIP and tarball contain this selection and the guides. Building the browser also requires the platform package above and the pinned upstream dependencies. The Mac package includes its native overlay. [Browse the release source](https://github.com/luxxle/luxxle-browser/tree/v158.1.100.64/src) · [Release notes and notices](https://github.com/luxxle/luxxle-browser/releases/tag/v158.1.100.64)

| Upstream project | Version | Source revision |
| --- | --- | --- |
| Brave Core | 1.100.59 | [`80c75da68097`](https://github.com/brave/brave-core/tree/80c75da68097f674d782368eae87463b89d1720e) |
| Chromium | 158.0.8127.92 | [`aa8057651dc3`](https://chromium.googlesource.com/chromium/src/+/aa8057651dc34373e52d0a0cefd7904a11b3e130/) |

Source files retain their copyright notices and applicable licenses. The browser includes third-party credits at `chrome://credits`. Platform-specific notices accompany the release. [Mozilla Public License 2.0](src/brave/LICENSE) · [Chromium license](src/LICENSE)
