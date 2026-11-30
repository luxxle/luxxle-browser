# Luxxle Browser desktop changelog

## 158.1.100.64

Luxxle released 158.1.100.64 for Windows x64 and macOS on Apple silicon. Both editions use Brave Core 1.100.59 and Chromium 158.0.8127.92. [Release, source and platform notices](https://github.com/luxxle/luxxle-browser/releases/tag/v158.1.100.64)

### Windows changes since 158.1.100.63

- The new-tab app menu replaces the Forums shortcut with Finance and opens News at its updated address.
- **Add favorite** now appears inside the grid alongside saved favorites. The pronunciation button beside the Luxxle wordmark was removed.
- The new-tab page refreshes the signed-in account photo when the browser profile photo changes. The browser also retries a failed photo download during a later account check.
- A search-history suggestion can now show a place name with its usual capitalization. For example, a saved search for `seattle` can appear as **Seattle**. Removing the suggestion deletes the original history entry. [Search suggestion implementation](https://github.com/luxxle/luxxle-browser/blob/v158.1.100.64/src/components/omnibox/browser/base_search_provider.cc)
