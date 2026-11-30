# Luxxle Browser

Luxxle is a desktop browser built on Brave Origin and Chromium, with Luxxle Search, a custom new-tab page, and Brave Shields. [Download the signed browser](https://luxxle.com/browser) · [Desktop changelog](CHANGELOG_DESKTOP.md) · [Releases](https://github.com/luxxle/luxxle-browser/releases)

## Build from source

The default branch builds the public developer edition for Windows x64 and Apple silicon Macs. Install the platform prerequisites first. Use a short Windows path such as `C:\dev` or a Mac development directory with room for a Chromium checkout. [Windows prerequisites and launch instructions](docs/windows.md) · [Mac prerequisites and launch instructions](docs/macos.md)

```sh
git clone https://github.com/luxxle/luxxle-browser.git
cd luxxle-browser
python3 build.py init
python3 build.py build
```

On Windows, use `py -3` in place of `python3` if you installed the Python launcher. The script prepares a sibling directory named `luxxle-browser-work`, fetches the pinned public dependencies and applies the Luxxle source from this clone. The build uses redistributable artwork and produces a browser for local use. The platform guides show how to launch it with a separate profile.

| Build | Output under `luxxle-browser-work/src/out/LuxxleDeveloper/` |
| --- | --- |
| Windows x64 | `luxxle.exe` |
| macOS arm64 | `Luxxle.app` |

## Source and releases

Luxxle's shared browser changes live in `src/`. Platform-specific changes are applied on top. Upstream dependencies are pinned so the build can fetch the same revisions each time. [Upstream revisions](source-overlay.json) · [Developer guide and source map](docs/README.md)

The developer edition uses Brave Core **1.100.59** and Chromium **158.0.8127.92** as its base. The About page links to the Git revision used for the local build. Its artwork and update configuration differ from the signed **158.1.100.64** distribution. The historical release page records the published source selection, platform-specific source offers, original build instructions, signed downloads and notices. [Luxxle 158.1.100.64](https://github.com/luxxle/luxxle-browser/releases/tag/v158.1.100.64)

## Reporting and contributing

Use GitHub Issues for browser and build bugs. For a suspected security vulnerability, use GitHub's private reporting form to contact the maintainers. [Report a bug](https://github.com/luxxle/luxxle-browser/issues/new/choose) · [Report a vulnerability privately](https://github.com/luxxle/luxxle-browser/security/advisories/new) · [Contributing](CONTRIBUTING.md)

Source files and third-party assets retain their individual licenses and copyright notices. The browser includes third-party credits at `chrome://credits`. [Artwork sources and licenses](licenses/ARTWORK.md) · [License information](LICENSE) · [Mozilla Public License 2.0](src/brave/LICENSE) · [Chromium license](src/LICENSE)
