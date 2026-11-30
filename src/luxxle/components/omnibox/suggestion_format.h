#ifndef LUXXLE_COMPONENTS_OMNIBOX_SUGGESTION_FORMAT_H_
#define LUXXLE_COMPONENTS_OMNIBOX_SUGGESTION_FORMAT_H_

#include "url/gurl.h"

namespace luxxle_suggest {

inline bool IsEndpoint(const GURL& url) {
  return url.is_valid() && url.SchemeIs("https") && !url.has_port() &&
         !url.has_username() && !url.has_password() &&
         url.host() == "luxxle.com" && url.path() == "/autocomplete";
}

inline bool IsThumbnail(const GURL& url) {
  if (!url.is_valid() || !url.SchemeIs("https") || url.has_port() ||
      url.has_username() || url.has_password()) {
    return false;
  }
  return url.host() == "luxxle.com" ||
         ((url.host() == "upload.wikimedia.org" ||
           url.host() == "thumb.wikimedia.org") &&
          url.path().starts_with("/wikipedia/"));
}

}  // namespace luxxle_suggest

#endif  // LUXXLE_COMPONENTS_OMNIBOX_SUGGESTION_FORMAT_H_
