// Copyright 2026 Luxxle Inc. All rights reserved.

#ifndef LUXXLE_BROWSER_LUXXLE_ADBLOCK_GLOBALS_H_
#define LUXXLE_BROWSER_LUXXLE_ADBLOCK_GLOBALS_H_

namespace brave_shields {
class AdBlockService;
}

namespace luxxle {

// Get or create the global AdBlockService singleton.
// Returns nullptr if the browser process isn't ready yet.
brave_shields::AdBlockService* GetAdBlockService();

}  // namespace luxxle

#endif  // LUXXLE_BROWSER_LUXXLE_ADBLOCK_GLOBALS_H_
