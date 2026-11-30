#ifndef BRAVE_BROWSER_LUXXLE_DIAGNOSTICS_H_
#define BRAVE_BROWSER_LUXXLE_DIAGNOSTICS_H_

#include "base/functional/callback_forward.h"

class PrefRegistrySimple;
class PrefService;

namespace luxxle_diagnostics {
void RegisterPrefs(PrefRegistrySimple* registry);
void RestoreConsent(PrefService* prefs);
void GetEnabled(base::OnceCallback<void(bool)> callback);
void SetEnabled(PrefService* prefs, bool enabled,
                base::OnceCallback<void(bool)> callback);
}  // namespace luxxle_diagnostics

#endif
