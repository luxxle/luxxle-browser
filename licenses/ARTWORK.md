# Artwork in the public developer build

The browser uses public Brave and Chromium icons, Luxxle’s product marks, and a locally bundled abstract landscape for the default new-tab background. Platform builds use the same source artwork on Windows and macOS. The Mac build compiles its icon catalog locally with Xcode.

| Artwork | Origin and terms |
| --- | --- |
| New-tab controls, WebUI icons, and native vector icons | The replacement SVG and Skia shapes come from Brave’s Nala 4.0.0 design system, the package pinned by Brave Core 1.100.59. Some SVGs use the browser’s current foreground color. The original package contains its license text. [Nala source](https://github.com/brave/leo) · [Published package](https://registry.npmjs.org/@brave/nala/-/nala-4.0.0.tgz) · [Included license](brave-nala/LICENSE.md) |
| Native browser and profile artwork inherited from Chromium and Brave | The build fetches these assets from the pinned upstream checkouts. Their original notices and applicable licenses accompany the source. [Chromium license](../src/LICENSE) · [Brave license](../src/brave/LICENSE) |
| Roboto webfonts on the new-tab page | Copyright 2011 The Roboto Project Authors. Distributed under the SIL Open Font License 1.1. [Font license](../src/brave/browser/resources/luxxle_new_tab/assets/fonts/OFL.txt) |
| Luxxle name, wordmarks, and product icons | These identify Luxxle Browser. The public build includes the Luxxle source marks and resized product icons. Luxxle retains its trademark rights. |
| Abstract new-tab landscape | Original artwork for this developer build, available under the [Mozilla Public License 2.0](../src/brave/LICENSE). |

Release 158.1.100.64 and the public developer build have different artwork. The release tag and its platform-specific source offers identify the materials for that distributed version.
