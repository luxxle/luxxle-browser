/// Lux Index ///

// --- WebUI compatibility shim ---
// Luxxle NTP was originally an extension; this shim polyfills the chrome.*
// APIs it used so the page runs as a WebUI at chrome://newtab.
(function() {
  if (typeof window.chrome === 'undefined') { window.chrome = {}; }
  var c = window.chrome;
  if (!c.cookies) {
    c.cookies = {
      get: function(details, callback) {
        const url = details && details.url ? details.url : '';
        const name = details && details.name ? details.name : '';
        if (!name || !url.startsWith('https://luxxle.com/')) {
          setTimeout(function() { callback(null); }, 0);
          return;
        }

        // WebUI data-source URLs support XHR, but not the Fetch API.
        const request = new XMLHttpRequest();
        request.open('GET', 'luxxle-cookie/' + encodeURIComponent(name));
        request.responseType = 'json';
        request.timeout = 5000;
        request.onload = function() {
          const cookie = request.status === 200 ? request.response : null;
          callback(cookie && cookie.value ?
            { name: name, value: cookie.value } : null);
        };
        request.onerror = request.ontimeout = function() { callback(null); };
        request.send();
      }
    };
  }
  if (!c.storage) {
    c.storage = {
      local: {
        get: function(keys, callback) {
          var result = {};
          var keyList;
          if (typeof keys === 'string') { keyList = [keys]; }
          else if (Array.isArray(keys)) { keyList = keys; }
          else if (keys && typeof keys === 'object') { keyList = Object.keys(keys); }
          else { keyList = []; }
          keyList.forEach(function(k) {
            var raw = window.localStorage.getItem(k);
            if (raw !== null) {
              try { result[k] = JSON.parse(raw); } catch (e) { result[k] = raw; }
            } else if (keys && typeof keys === 'object' && !Array.isArray(keys)) {
              result[k] = keys[k];
            }
          });
          setTimeout(function() { callback(result); }, 0);
        },
        set: function(items, callback) {
          Object.keys(items).forEach(function(k) {
            window.localStorage.setItem(k, JSON.stringify(items[k]));
          });
          if (callback) { setTimeout(callback, 0); }
        }
      }
    };
  }
})();

function deleteSearchBarContents() {
  document.getElementById('searchBox').value = '';
  ++autocompleteRequestId;
  clearAutocompleteContainer();
  document.getElementById("searchBar").classList.remove('autocompleteActive');
  document.getElementById("searchBox").focus();
  document.getElementById("deleteSearchBarContentsButton").classList.remove("show");
  adjustTextareaHeight(document.getElementById("searchBox"), "false");
}

document.getElementById("deleteSearchBarContentsButton").addEventListener("click", deleteSearchBarContents);

let luxxleTorPanel = null;
let luxxleTorPollTimer = null;
let luxxleTorInitialVisible = false;
let luxxleWebUiCallbackId = 0;
const luxxleWebUiCallbacks = {};

(function() {
  window.cr = window.cr || {};
  const previousWebUIResponse = window.cr.webUIResponse;
  window.cr.webUIResponse = function(id, success, response) {
    const callback = luxxleWebUiCallbacks[id];
    if (callback) {
      delete luxxleWebUiCallbacks[id];
      if (success) {
        callback.resolve(response);
      } else {
        callback.reject(response);
      }
      return;
    }
    if (typeof previousWebUIResponse === 'function') {
      previousWebUIResponse.apply(this, arguments);
    }
  };
})();

function luxxleSendWithPromise(message, ...args) {
  if (!window.chrome || typeof window.chrome.send !== 'function') {
    return Promise.reject(new Error('chrome.send unavailable'));
  }
  const callbackId = 'luxxle-callback-' + (++luxxleWebUiCallbackId);
  return new Promise(function(resolve, reject) {
    luxxleWebUiCallbacks[callbackId] = { resolve: resolve, reject: reject };
    window.chrome.send(message, [callbackId].concat(args));
  });
}

function getLuxxleInitialTorData() {
  if (typeof window.loadTimeData === 'undefined' ||
      typeof window.loadTimeData.getBoolean !== 'function') {
    return null;
  }
  if (!window.loadTimeData.getBoolean('isWindowTor')) {
    return null;
  }
  return {
    isTor: true,
    isDisabled: window.loadTimeData.getBoolean('isTorDisabled'),
    isConnected: false,
    status: window.loadTimeData.getBoolean('isTorDisabled') ?
      'disabled' : 'starting',
    disclaimerDismissed:
      window.loadTimeData.getBoolean('torDisclaimerDismissed')
  };
}

function createLuxxleTorPanel() {
  if (luxxleTorPanel) {
    return luxxleTorPanel;
  }

  const panel = document.createElement('section');
  panel.id = 'torStatusPanel';
  panel.className = 'torStatusPanel';
  panel.setAttribute('aria-live', 'polite');

  const badge = document.createElement('div');
  badge.className = 'torStatusBadge';

  const dot = document.createElement('span');
  dot.className = 'torStatusDot';
  dot.setAttribute('aria-hidden', 'true');

  const badgeText = document.createElement('div');
  const title = document.createElement('span');
  title.id = 'torStatusTitle';
  title.className = 'torStatusTitle';
  title.textContent = 'Tor window';

  const status = document.createElement('span');
  status.id = 'torStatusText';
  status.className = 'torStatusText';
  status.textContent = 'Connecting to Tor';

  badgeText.appendChild(title);
  badgeText.appendChild(status);
  badge.appendChild(dot);
  badge.appendChild(badgeText);

  const disclaimer = document.createElement('div');
  disclaimer.id = 'torDisclaimer';
  disclaimer.className = 'torDisclaimer';

  const disclaimerTitle = document.createElement('h2');
  disclaimerTitle.textContent = 'Private Window with Tor';

  const disclaimerBody = document.createElement('p');
  disclaimerBody.textContent =
    'Luxxle routes site traffic through the Tor network in this window. Pages may load more slowly. Avoid signing in or sharing identifying details if you need stronger anonymity.';

  const actions = document.createElement('div');
  actions.className = 'torDisclaimerActions';

  const dismissButton = document.createElement('button');
  dismissButton.id = 'torDisclaimerDismiss';
  dismissButton.className = 'torDisclaimerButton';
  dismissButton.type = 'button';
  dismissButton.textContent = 'Got it';

  const settingsButton = document.createElement('button');
  settingsButton.className = 'torDisclaimerLink';
  settingsButton.type = 'button';
  settingsButton.textContent = 'Tor settings';

  actions.appendChild(dismissButton);
  actions.appendChild(settingsButton);
  disclaimer.appendChild(disclaimerTitle);
  disclaimer.appendChild(disclaimerBody);
  disclaimer.appendChild(actions);
  panel.appendChild(badge);
  panel.appendChild(disclaimer);
  document.body.appendChild(panel);

  dismissButton.addEventListener('click', function() {
    disclaimer.classList.add('hidden');
    try {
      window.localStorage.setItem('luxxleTorDisclaimerDismissed', 'true');
    } catch (e) {
    }
    luxxleSendWithPromise('dismissLuxxleTorDisclaimer').catch(function() {});
  });

  settingsButton.addEventListener('click', function() {
    window.location.href = 'luxxle://settings/privacy';
  });

  luxxleTorPanel = panel;
  return panel;
}

function updateLuxxleTorPanel(data) {
  const panel = createLuxxleTorPanel();
  if (!data || !data.isTor) {
    if (luxxleTorInitialVisible) {
      return;
    }
    panel.classList.remove('show');
    return;
  }

  const statusText = panel.querySelector('#torStatusText');
  const disclaimer = panel.querySelector('#torDisclaimer');
  panel.classList.add('show');
  panel.classList.remove('tor-connected', 'tor-connecting', 'tor-disabled');

  if (data.isDisabled) {
    panel.classList.add('tor-disabled');
    statusText.textContent = 'Tor is disabled';
  } else if (data.isConnected) {
    panel.classList.add('tor-connected');
    statusText.textContent = 'Connected to Tor';
  } else if (data.status === 'circuit') {
    panel.classList.add('tor-connecting');
    statusText.textContent = 'Building Tor circuit';
  } else {
    panel.classList.add('tor-connecting');
    statusText.textContent = 'Starting Tor';
  }

  if (data.disclaimerDismissed) {
    disclaimer.classList.add('hidden');
  } else {
    disclaimer.classList.remove('hidden');
  }
}

function initLuxxleTorStatus() {
  const initialTorData = getLuxxleInitialTorData();
  if (initialTorData) {
    try {
      initialTorData.disclaimerDismissed =
        initialTorData.disclaimerDismissed ||
        window.localStorage.getItem('luxxleTorDisclaimerDismissed') === 'true';
    } catch (e) {
    }
    luxxleTorInitialVisible = true;
    updateLuxxleTorPanel(initialTorData);
    refreshLuxxleTorStatus();
    if (!luxxleTorPollTimer) {
      luxxleTorPollTimer = window.setInterval(refreshLuxxleTorStatus, 1500);
    }
  }
}

function refreshLuxxleTorStatus() {
  luxxleSendWithPromise('getLuxxleTorStatus')
    .then(updateLuxxleTorPanel)
    .catch(function() {});
}

window.addEventListener('DOMContentLoaded', initLuxxleTorStatus);

// Newtab Script

var languageStrings= {
  danish: {
    account: "Konto",
    search: "Søg",
    images: "Billeder",
    videos: "Videoer",
    news: "Nyheder",
    finance: "Finans",
    maps: "Kort",
    travel: "Rejser",
    books: "Bøger",
    forums: "Fora",
    luxChat: "LuxChat",
    searchNavSaves: "Gemt",
    apps: "Apps",
    signIn: "Log ind",
    signOut: "Log ud",
    language: "Sprog",
    searchForImages: "Søg efter billeder",
    searchTheWeb: "Søg på nettet",
    menu: "Menu",
    close: "Luk",
    html: "lang='da-DK'",
    newTab: "Ny fane",
    beLuminous: "VÃ¦r lysende",
    learnMore: "LÃ¦r mere",
    home: "Hjem",
    preferences: "PrÃ¦ferencer",
    about: "Om",
    legal: "Gyldige",
    privacy: "Privatliv",
    terms: "VilkÃ¥r",
    ranking: "Ranking",
    contact: "Kontakt",
    faq: "FAQ",
    downloads: "OverfÃ¸rsler",
    lenses: "Linser",
    ai: "AI",
    addShortcut: "TilfÃ¸j genvej",
    name: "Navn",
    URL: "URL",
    Save: "Gem",
    Cancel: "Annuller",
    shortcutSettings: "Genvejsindstillinger",
    showShortcuts: "Vis genveje",
    onlyShowCustomShortcuts: "Vis kun brugerdefinerede genveje",
    create: "Skabe",
    shortcutsDisclosure: "(Genveje kommer fra din browser eller er indstillet af dig. Luxxle ser dem ikke.)",
  },
  german: {
    account: "Konto",
    search: "Suche",
    images: "Bilder",
    videos: "Videos",
    news: "Nachrichten",
    finance: "Finanzen",
    maps: "Karten",
    travel: "Reisen",
    books: "Bücher",
    forums: "Foren",
    luxChat: "LuxChat",
    searchNavSaves: "Gespeichert",
    apps: "Anwendungen",
    signIn: "Anmelden",
    signOut: "Abmelden",
    language: "Sprache",
    searchForImages: "Suchen Sie nach Bildern",
    searchTheWeb: "Durchsuche das Web",
    menu: "Menü",
    close: "Schließen",
    html: "lang='de-DE'",
    newTab: "Neue Registerkarte",
    beLuminous: "Sei leuchtend",
    learnMore: "Erfahren Sie mehr",
    home: "Zuhause",
    preferences: "Einstellungen",
    about: "Ãœber",
    legal: "Legal",
    privacy: "PrivatsphÃ¤re",
    terms: "Bedingungen",
    ranking: "Rangfolge",
    contact: "Kontakt",
    faq: "FAQ",
    downloads: "Woche",
    lenses: "Linsen",
    ai: "AI",
    addShortcut: "VerknÃ¼pfung hinzufÃ¼gen",
    name: "Name",
    URL: "URL",
    Save: "Speichern",
    Cancel: "Abbrechen",
    shortcutSettings: "VerknÃ¼pfungseinstellungen",
    showShortcuts: "VerknÃ¼pfungen anzeigen",
    onlyShowCustomShortcuts: "Nur benutzerdefinierte VerknÃ¼pfungen anzeigen",
    create: "Schaffen",
    shortcutsDisclosure: "(Shortcuts kommen von Ihrem Browser oder werden von Ihnen festgelegt. Luxxle sieht sie nicht.)",
  },
  english: {
    account: "Account",
    search: "Search",
    images: "Images",
    videos: "Videos",
    news: "News",
    finance: "Finance",
    maps: "Maps",
    travel: "Travel",
    books: "Books",
    forums: "Forums",
    luxChat: "LuxChat",
    searchNavSaves: "Saves",
    apps: "Apps",
    signIn: "Sign In",
    signOut: "Sign Out",
    language: "Language",
    searchForImages: "Search for images",
    searchTheWeb: "Search the web",
    menu: "Menu",
    close: "Close",
    html: "lang='en-US'",
    newTab: "New Tab",
    beLuminous: "Be Luminous",
    learnMore: "Learn More",
    home: "Home",
    preferences: "Preferences",
    about: "About",
    legal: "Legal",
    privacy: "Privacy",
    terms: "Terms",
    ranking: "Ranking",
    contact: "Contact",
    faq: "FAQ",
    downloads: "Downloads",
    lenses: "Lenses",
    ai: "AI",
    addShortcut: "Add Shortcut",
    name: "Name",
    URL: "URL",
    Save: "Save",
    Cancel: "Cancel",
    shortcutSettings: "Shortcut Settings",
    showShortcuts: "Show Shortcuts",
    onlyShowCustomShortcuts: "Only Show Custom Shortcuts",
    create: "Create",
    shortcutsDisclosure: "Data for this feature comes from your browser or you.<br>Luxxle does not see or collect it.",
  },
  spanish: {
    account: "Cuenta",
    search: "Búsqueda",
    images: "Imágenes",
    videos: "Videos",
    news: "Noticias",
    finance: "Finanzas",
    maps: "Mapas",
    travel: "Viajes",
    books: "Libros",
    forums: "Foros",
    luxChat: "LuxChat",
    searchNavSaves: "Guardados",
    apps: "aplicaciones",
    signIn: "Iniciar sesión",
    signOut: "Cerrar sesión",
    language: "Idioma",
    searchForImages: "Buscar imágenes",
    searchTheWeb: "Busca en la web",
    menu: "Menú",
    close: "Cerrar",
    html: "lang='es-MX'",
    newTab: "Nueva pestaÃ±a",
    beLuminous: "Ser luminoso",
    learnMore: "Aprende mÃ¡s",
    home: "Casa",
    preferences: "Preferencias",
    about: "Acerca de",
    legal: "Legal",
    privacy: "Intimidad",
    terms: "Condiciones",
    ranking: "ClasificaciÃ³n",
    contact: "Contacto",
    faq: "FAQ",
    downloads: "Descargas",
    lenses: "Lentes",
    ai: "AI",
    addShortcut: "Agregar acceso directo",
    name: "Nombre",
    URL: "URL",
    Save: "Guardar",
    Cancel: "Cancelar",
    shortcutSettings: "ConfiguraciÃ³n de accesos directos",
    showShortcuts: "Mostrar accesos directos",
    onlyShowCustomShortcuts: "Mostrar solo accesos directos personalizados",
    create: "Crear",
    shortcutsDisclosure: "(Los atajos provienen de tu navegador o los configuras tÃº. Luxxle no los ve.)",
  },
  finnish: {
    account: "Tili",
    search: "Hae",
    images: "Kuvat",
    videos: "Videot",
    news: "Uutiset",
    finance: "Talous",
    maps: "Kartat",
    travel: "Matkailu",
    books: "Kirjat",
    forums: "Keskustelupalstat",
    luxChat: "LuxChat",
    searchNavSaves: "Tallennetut",
    apps: "Sovellukset",
    signIn: "Kirjaudu sisään",
    signOut: "Kirjaudu ulos",
    language: "Kieli",
    searchForImages: "Etsi kuvia",
    searchTheWeb: "Hae verkosta",
    menu: "Menu",
    close: "Sulje",
    html: "lang='fi-FI'",
    newTab: "Uusi vÃ¤lilehti",
    beLuminous: "Ole valoisa",
    learnMore: "LisÃ¤tietoja",
    home: "Koti",
    preferences: "Asetukset",
    about: "Noin",
    legal: "Laillinen",
    privacy: "Yksityisyys",
    terms: "Ehdot",
    ranking: "Sijoitus",
    contact: "Ottaa yhteyttÃ¤",
    faq: "FAQ",
    downloads: "Lataukset",
    lenses: "Linssit",
    ai: "AI",
    addShortcut: "LisÃ¤Ã¤ pikakuvake",
    name: "Nimi",
    URL: "URL",
    Save: "Tallenna",
    Cancel: "Peruuta",
    shortcutSettings: "PikanÃ¤ppÃ¤inasetukset",
    showShortcuts: "NÃ¤ytÃ¤ pikanÃ¤ppÃ¤imet",
    onlyShowCustomShortcuts: "NÃ¤ytÃ¤ vain mukautetut pikanÃ¤ppÃ¤imet",
    create: "Luoda",
    shortcutsDisclosure: "(Pikakuvakkeet tulevat selaimestasi tai olet asettanut ne itse. Luxxle ei nÃ¤e niitÃ¤.)",
  },
  french: {
    account: "Compte",
    search: "Chercher",
    images: "Images",
    videos: "Vidéos",
    news: "Nouvelles",
    finance: "Finance",
    maps: "Plans",
    travel: "Voyages",
    books: "Livres",
    forums: "Forums",
    luxChat: "LuxChat",
    searchNavSaves: "Enregistrements",
    apps: "applications",
    signIn: "Se connecter",
    signOut: "Se déconnecter",
    language: "Langue",
    searchForImages: "Rechercher des images",
    searchTheWeb: "Rechercher sur le Web",
    menu: "Menu",
    close: "Fermer",
    html: "lang='fr-FR'",
    newTab: "Nouvel onglet",
    beLuminous: "Soyez lumineux",
    learnMore: "Apprendre encore plus",
    home: "Domicile",
    preferences: "PrÃ©fÃ©rences",
    about: "Ã€ propos",
    legal: "LÃ©gal",
    privacy: "IntimitÃ©",
    terms: "Termes",
    ranking: "Classement",
    contact: "Contacter",
    faq: "FAQ",
    downloads: "TÃ©lÃ©chargements",
    lenses: "Lentilles",
    ai: "AI",
    addShortcut: "Ajouter un raccourci",
    name: "Nom",
    URL: "URL",
    Save: "Enregistrer",
    Cancel: "Annuler",
    shortcutSettings: "ParamÃ¨tres des raccourcis",
    showShortcuts: "Afficher les raccourcis",
    onlyShowCustomShortcuts: "Afficher uniquement les raccourcis personnalisÃ©s",
    create: "CrÃ©er",
    shortcutsDisclosure: "(Les raccourcis proviennent de votre navigateur ou sont dÃ©finis par vous. Luxxle ne les voit pas.)",
  },
  italian: {
    account: "Account",
    search: "Ricerca",
    images: "immagini",
    videos: "Video",
    news: "Notizie",
    finance: "Finanza",
    maps: "Mappe",
    travel: "Viaggi",
    books: "Libri",
    forums: "Forum",
    luxChat: "LuxChat",
    searchNavSaves: "Salvataggi",
    apps: "App",
    signIn: "Accedi",
    signOut: "Esci",
    language: "Lingua",
    searchForImages: "Cerca immagini",
    searchTheWeb: "Cerca nel web",
    menu: "Menu",
    close: "Chiudi",
    html: "lang='it-IT'",
    newTab: "Nuova scheda",
    beLuminous: "Sii luminoso",
    learnMore: "Per saperne di piÃ¹",
    home: "Casa",
    preferences: "Preferenze",
    about: "Di",
    legal: "Legale",
    privacy: "Privacy",
    terms: "Termini",
    ranking: "Classifica",
    contact: "Contatto",
    faq: "FAQ",
    downloads: "Download",
    lenses: "Lenti a contatto",
    ai: "AI",
    addShortcut: "Aggiungi scorciatoia",
    name: "Nome",
    URL: "URL",
    Save: "Salva",
    Cancel: "Annulla",
    shortcutSettings: "Impostazioni scorciatoie",
    showShortcuts: "Mostra scorciatoie",
    onlyShowCustomShortcuts: "Mostra solo scorciatoie personalizzate",
    create: "Creare",
    shortcutsDisclosure: "(Le scorciatoie provengono dal tuo browser o sono impostate da te. Luxxle non le vede.)",
  },
  dutch: {
    account: "Account",
    search: "Zoeken",
    images: "Afbeeldingen",
    videos: "Videos",
    news: "Nieuws",
    finance: "Financiën",
    maps: "Kaarten",
    travel: "Reizen",
    books: "Boeken",
    forums: "Forums",
    luxChat: "LuxChat",
    searchNavSaves: "Opgeslagen",
    apps: "Apps",
    signIn: "Aanmelden",
    signOut: "Afmelden",
    language: "Taal",
    searchForImages: "Zoek naar afbeeldingen",
    searchTheWeb: "Zoeken op het internet",
    menu: "Menu",
    close: "Sluiten",
    html: "lang='nl-NL'",
    newTab: "Nieuw tabblad",
    beLuminous: "Wees lichtgevend",
    learnMore: "Kom meer te weten",
    home: "Huis",
    preferences: "Voorkeuren",
    about: "Over",
    legal: "Juridisch",
    privacy: "Privacy",
    terms: "Voorwaarden",
    ranking: "Ranglijst",
    contact: "Contact",
    faq: "FAQ",
    downloads: "Downloadt",
    lenses: "Lenzen",
    ai: "AI",
    addShortcut: "Snelkoppeling toevoegen",
    name: "Naam",
    URL: "URL",
    Save: "Opslaan",
    Cancel: "Annuleren",
    shortcutSettings: "Snelkoppeling Instellingen",
    showShortcuts: "Snelkoppelingen tonen",
    onlyShowCustomShortcuts: "Alleen aangepaste snelkoppelingen tonen",
    create: "Scheppen",
    shortcutsDisclosure: "(Snelkoppelingen komen van je browser of zijn door jou ingesteld. Luxxle ziet ze niet.)",
  },
  norwegian: {
    account: "Konto",
    search: "Søk",
    images: "Bilder",
    videos: "Videoer",
    news: "Nyheter",
    finance: "Finans",
    maps: "Kart",
    travel: "Reiser",
    books: "Bøker",
    forums: "Fora",
    luxChat: "LuxChat",
    searchNavSaves: "Lagret",
    apps: "Apper",
    signIn: "Logg inn",
    signOut: "Logg ut",
    language: "Språk",
    searchForImages: "Søk etter bilder",
    searchTheWeb: "Søke på nettet",
    menu: "Meny",
    close: "Lukk",
    html: "lang='no-NO'",
    newTab: "Ny fane",
    beLuminous: "VÃ¦r lysende",
    learnMore: "LÃ¦re mer",
    home: "Hjem",
    preferences: "Preferanser",
    about: "Om",
    legal: "Lovlig",
    privacy: "Personvern",
    terms: "VilkÃ¥r",
    ranking: "Rangering",
    contact: "Ta kontakt med",
    faq: "FAQ",
    downloads: "Nedlastinger",
    lenses: "Linser",
    ai: "AI",
    addShortcut: "Legg til snarvei",
    name: "Navn",
    URL: "URL",
    Save: "Lagre",
    Cancel: "Avbryt",
    shortcutSettings: "Snarveiinnstillinger",
    showShortcuts: "Vis snarveier",
    onlyShowCustomShortcuts: "Vis kun egendefinerte snarveier",
    create: "Skape",
    shortcutsDisclosure: "(Snarveier kommer fra nettleseren din eller er satt av deg. Luxxle ser dem ikke.)",
  },
  polish: {
    account: "Konto",
    search: "Szukaj",
    images: "Obrazy",
    videos: "Filmy",
    news: "Aktualności",
    finance: "Finanse",
    maps: "Mapy",
    travel: "Podróże",
    books: "Książki",
    forums: "Fora",
    luxChat: "LuxChat",
    searchNavSaves: "Zapisane",
    apps: "Aplikacje",
    signIn: "Zaloguj się",
    signOut: "Wyloguj się",
    language: "Język",
    searchForImages: "Wyszukaj obrazy",
    searchTheWeb: "Przeszukaj sieć",
    menu: "Menu",
    close: "Zamknij",
    html: "lang='pl-PL'",
    newTab: "Nowa karta",
    beLuminous: "BÄ…dÅº Å›wietlisty",
    learnMore: "Ucz siÄ™ wiÄ™cej",
    home: "Dom",
    preferences: "Preferencje",
    about: "O",
    legal: "Prawny",
    privacy: "PrywatnoÅ›Ä‡",
    terms: "Warunki",
    ranking: "Zaszeregowanie",
    contact: "Kontakt",
    faq: "FAQ",
    downloads: "PobraÅ„",
    lenses: "Soczewki",
    ai: "AI",
    addShortcut: "Dodaj skrÃ³t",
    name: "Nazwa",
    URL: "URL",
    Save: "Zapisz",
    Cancel: "Anuluj",
    shortcutSettings: "Snarveiinnstillinger",
    showShortcuts: "Vis snarveier",
    onlyShowCustomShortcuts: "Vis kun egendefinerte snarveier",
    create: "TworzyÄ‡",
    shortcutsDisclosure: "(SkrÃ³ty pochodzÄ… z Twojej przeglÄ…darki lub sÄ… przez Ciebie ustawione. Luxxle ich nie widzi.)",
  },
  portuguese: {
    account: "Conta",
    search: "Procurar",
    images: "Imagens",
    videos: "Vídeos",
    news: "Notícias",
    finance: "Finanças",
    maps: "Mapas",
    travel: "Viagens",
    books: "livros",
    forums: "Fóruns",
    luxChat: "LuxChat",
    searchNavSaves: "Guardados",
    apps: "Aplicativos",
    signIn: "Entrar",
    signOut: "Sair",
    language: "Língua",
    searchForImages: "Pesquisar imagens",
    searchTheWeb: "Pesquise na internet",
    menu: "Menu",
    close: "Fechar",
    html: "lang='pt-BR'",
    newTab: "Nova guia",
    beLuminous: "Seja luminoso",
    learnMore: "Saber mais",
    home: "Casa",
    preferences: "PreferÃªncias",
    about: "Cerca de",
    legal: "JurÃ­dico",
    privacy: "Privacidade",
    terms: "Termos",
    ranking: "Ranking",
    contact: "Contato",
    faq: "FAQ",
    downloads: "Downloads",
    lenses: "Lentes",
    ai: "AI",
    addShortcut: "Adicionar atalho",
    name: "Nome",
    URL: "URL",
    Save: "Salvar",
    Cancel: "Cancelar",
    shortcutSettings: "ConfiguraÃ§Ãµes de Atalhos",
    showShortcuts: "Mostrar Atalhos",
    onlyShowCustomShortcuts: "Mostrar somente Atalhos Personalizados",
    create: "Criar",
    shortcutsDisclosure: "(Os atalhos vÃªm do seu navegador ou sÃ£o definidos por vocÃª. Luxxle nÃ£o os vÃª.)",
  },
  swedish: {
    account: "Konto",
    search: "Sök",
    images: "Bilder",
    videos: "videoklipp",
    news: "Nyheter",
    finance: "Ekonomi",
    maps: "Kartor",
    travel: "Resor",
    books: "Böcker",
    forums: "Forum",
    luxChat: "LuxChat",
    searchNavSaves: "Sparat",
    apps: "Appar",
    signIn: "Logga in",
    signOut: "Logga ut",
    language: "Språk",
    searchForImages: "Sök efter bilder",
    searchTheWeb: "Sök på webben",
    menu: "Meny",
    close: "Stäng",
    html: "lang='sv-SE'",
    newTab: "Fliken Nytt",
    beLuminous: "Var lysande",
    learnMore: "LÃ¤s mer",
    home: "Hem",
    preferences: "InstÃ¤llningar",
    about: "Handla om",
    legal: "RÃ¤ttslig",
    privacy: "Integritet",
    terms: "Villkor",
    ranking: "Ranking",
    contact: "Kontakt",
    faq: "FAQ",
    downloads: "Nedladdningar",
    lenses: "Linser",
    ai: "AI",
    addShortcut: "LÃ¤gg till genvÃ¤g",
    name: "Namn",
    URL: "URL",
    Save: "Spara",
    Cancel: "Avbryt",
    shortcutSettings: "GenvÃ¤gsinstÃ¤llningar",
    showShortcuts: "Visa genvÃ¤gar",
    onlyShowCustomShortcuts: "Visa endast anpassade genvÃ¤gar",
    create: "Skapa",
    shortcutsDisclosure: "(GenvÃ¤gar kommer frÃ¥n din webblÃ¤sare eller Ã¤r instÃ¤llda av dig. Luxxle ser dem inte.)",
}};

function localizeNewTab(language){
  var langValue = languageStrings[language]["html"].match(/'([^']+)'/)[1];
  document.documentElement.setAttribute('lang', langValue);
  document.getElementById("newTabTitle").textContent = languageStrings[language]["newTab"]; // New Tab
}

// Initialize market, then change it if the user has a cookie preference set
var market = 'en-US';
// Initialize Language
var language = "english";
var preferences = null;



// Get the preferences cookie
// Wait for DOM to be fully loaded before localizing
document.addEventListener('DOMContentLoaded', function() {
  // Get the preferences cookie and localize
  chrome.cookies.get({ url: "https://luxxle.com/", name: 'preferences' }, function (cookie) {
    if (cookie) {
      try {
        var decoded_preferences_cookie = decodeURIComponent(cookie.value);
        var preferences = JSON.parse(decoded_preferences_cookie);
        language = preferences["language"] || "english"; // Use preference or default to English
      } catch (e) {
        console.error("Error parsing preferences cookie: ", e);
      }
    }
    
    // Call localization with the determined language
    if (!Object.hasOwn(languageStrings, language)) language = 'english';
    localizeNewTab(language);
    document.querySelectorAll('[data-home-label]').forEach(element => {
      const value = languageStrings[language][element.dataset.homeLabel];
      if (value) element.textContent = value;
    });
  });
});

var page = 'luxsearch';

function adjustTextareaHeight(textarea, isMobile) {
  textarea.style.height = "auto";
  var newHeight = textarea.scrollHeight;
  if (isMobile === "false") {
      newHeight = newHeight - 22.18;
  }
  if (isMobile === "true") {
      newHeight = newHeight - 22.18;
  }

  if (newHeight < 200) {
      if (textarea.style.overflowY === "scroll") {
          textarea.style.overflowY = "hidden";
      }
      textarea.style.height = newHeight + 'px';
  } else {
      textarea.style.height = 200 + "px";
      textarea.style.overflowY = "scroll";
  }
}

function initializeTextarea(textareaId, isMobile) {
  const textarea = document.getElementById(textareaId);

  // Adjust height on input
  textarea.addEventListener('input', function(e) {
      adjustTextareaHeight(e.target, isMobile);
  });

  // Initialize height on page load
  adjustTextareaHeight(textarea, isMobile);
}

document.addEventListener('DOMContentLoaded', function() {
  initializeTextarea("searchBox", "false"); // Replace "false" with "true" if it's a mobile device
});

function showHideSearchIcon() {
  var searchBoxValue = document.getElementById("searchBox").value;
  var searchBarWrapper = document.getElementById("searchBarWrapper");
  var autocompleteContainer = document.getElementById("autocompleteContainer");

  if (searchBoxValue.trim() !== "") {
      searchBarWrapper.classList.add("notEmpty");
  } else {
      searchBarWrapper.classList.remove("notEmpty");
      // Don't clear autocomplete in chat mode (it's already hidden)
      if(typeof window.currentMode === 'undefined' || window.currentMode !== "chat"){
        clearAutocompleteContainer();
      }
  }
}

function hideSearchIcon() {
  var searchBoxValue = document.getElementById("searchBox").value;
  if(document.getElementById("searchBarWrapper")){
      var searchBarWrapper = document.getElementById("searchBarWrapper");
  }

  searchBarWrapper.classList.remove("notEmpty");
}

document.getElementById("searchBox").addEventListener("input", function() {
  showHideSearchIcon();
  getAutocomplete();
});

searchBox.addEventListener("focus", function() {
  showHideSearchIcon();
});

// If you still want to use click event, add it in addition to the existing one
searchBox.addEventListener("click", function() {
  showHideSearchIcon();
});

// --- Mojo searchbox client ---
// Talks to Chromium's RealboxHandler (browser process), which drives the same
// AutocompleteController used by the omnibox. Suggestions come from the user's
// configured default search engine plus local history/bookmarks. No CSP / CORS /
// bot-challenge issues because the network request is made browser-side.
let searchboxHandler = null;
let searchboxCallbackRouter = null;
let searchboxMojom = null;
let suggestInventory = null;
let lastQueryString = '';
let lastMatches = [];
let autocompleteCache = new Map();
let autocompleteRequestId = 0;
let activeRealboxRequestId = 0;

async function initSearchbox() {
  if (searchboxHandler) { return; }
  const mojom = await import(
    '//resources/mojo/components/omnibox/browser/searchbox.mojom-webui.js');
  const fuseboxMojom = await import(
    '//resources/mojo/components/omnibox/browser/fusebox_action.mojom-webui.js');
  if (searchboxHandler) { return; }
  searchboxMojom = mojom;
  suggestInventory = fuseboxMojom.SuggestInventory;
  searchboxCallbackRouter = new mojom.PageCallbackRouter();
  searchboxHandler = new mojom.PageHandlerRemote();
  searchboxCallbackRouter.autocompleteResultChanged.addListener(
    onMojoAutocompleteResult);
  mojom.PageHandlerFactory.getRemote().createPageHandler(
    searchboxCallbackRouter.$.bindNewPipeAndPassRemote(),
    searchboxHandler.$.bindNewPipeAndPassReceiver());
}

function onMojoAutocompleteResult(result) {
  if (!result || result.queryId !== activeRealboxRequestId) { return; }
  if (activeRealboxRequestId !== autocompleteRequestId) { return; }
  if (!lastQueryString.trim()) { clearAutocompleteContainer(); return; }
  if (document.getElementById('searchBox').value.trim() === '') { return; }
  lastMatches = (result && result.matches) ? result.matches : [];
  renderMojoMatches(lastMatches);
}

async function getAutocomplete() {
  if (typeof window.currentMode !== 'undefined' && window.currentMode === 'chat') { return; }
  const query = document.getElementById('searchBox').value;
  const requestId = ++autocompleteRequestId;
  lastQueryString = query;
  if (query.trim() === '') {
    clearAutocompleteContainer();
    activeRealboxRequestId = 0;
    if (searchboxHandler) { searchboxHandler.stopAutocomplete(true); }
    return;
  }

  try {
    const completions = await getLuxxleAutocomplete(query);
    if (requestId !== autocompleteRequestId) { return; }
    if (document.getElementById('searchBox').value.trim() === '') { return; }
    if (renderLuxxleCompletions(completions)) {
      activeRealboxRequestId = 0;
      return;
    }
  } catch (err) {
    console.log('luxxle autocomplete failed, using browser fallback:', err);
  }

  if (requestId !== autocompleteRequestId) { return; }
  try {
    await initSearchbox();
    if (requestId !== autocompleteRequestId) { return; }
    activeRealboxRequestId = requestId;
    const input = document.getElementById('searchBox');
    searchboxHandler.queryAutocomplete(
      requestId, null, query, true, input.selectionStart ?? query.length,
      suggestInventory.kDefault, false, '',
      searchboxMojom.InputMethod.kKeyboard);
  } catch (err) {
    console.log('searchbox init/query failed:', err);
  }
}

async function getLuxxleAutocomplete(query) {
  const params = new URLSearchParams({
    q: query,
    market: market || 'en-US',
    images: 'true'
  });
  const cacheKey = params.toString();
  if (autocompleteCache.has(cacheKey)) {
    return autocompleteCache.get(cacheKey);
  }

  // WebUI data-source URLs support XHR, but not the Fetch API.
  const completions = await new Promise((resolve, reject) => {
    const request = new XMLHttpRequest();
    request.open('GET', 'luxxle-autocomplete/' + encodeURIComponent(cacheKey));
    request.responseType = 'json';
    request.timeout = 5000;
    request.onload = () => {
      if (request.status !== 200) {
        reject(new Error('autocomplete returned ' + request.status));
      } else if (!Array.isArray(request.response)) {
        reject(new Error('autocomplete returned invalid JSON'));
      } else {
        resolve(request.response);
      }
    };
    request.onerror = () => reject(new Error('autocomplete request failed'));
    request.ontimeout = () => reject(new Error('autocomplete request timed out'));
    request.onabort = () => reject(new Error('autocomplete request aborted'));
    request.send();
  });

  // Empty responses can represent a transient browser-side network failure.
  if (Array.isArray(completions[1]) && completions[1].length > 0) {
    autocompleteCache.set(cacheKey, completions);
  }
  return completions;
}

function clearAutocompleteContainer() {
  const autocompleteContainer = document.getElementById("autocompleteContainer");
  const searchBar = document.getElementById("searchBar");

  while (autocompleteContainer.firstChild) {
      autocompleteContainer.removeChild(autocompleteContainer.firstChild);
  }
  const input = document.getElementById('searchBox');
  input.setAttribute('aria-expanded', 'false');
  input.removeAttribute('aria-activedescendant');
  autocompleteContainer.style.display = "none";
  searchBar.classList.remove('autocompleteActive');
}

function makeSearchIconSvg() {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  const p = document.createElementNS('http://www.w3.org/2000/svg', 'path');
  svg.setAttribute('fill', 'currentColor');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.classList.add('autocompleteIcon');
  p.setAttribute('d',
    'M10.498 2a8.498 8.498 0 1 0 5.843 14.67l4.292 4.291a.8.8 0 1 0 1.131-1.13l-4.367-4.368A8.498 8.498 0 0 0 10.499 2M3.6 10.498a6.898 6.898 0 1 1 13.797 0 6.898 6.898 0 0 1-13.797 0');
  p.setAttribute('fill-rule', 'evenodd');
  svg.appendChild(p);
  return svg;
}

const MAX_AUTOCOMPLETE_SUGGESTIONS = 8;

function renderLuxxleCompletions(completions) {
  const suggestions = Array.isArray(completions && completions[1]) ?
    completions[1] : [];
  const visible = suggestions.map((text, index) => ({text, index}))
      .filter(({text}) => typeof text === 'string' && text.trim())
      .slice(0, MAX_AUTOCOMPLETE_SUGGESTIONS);
  if (!visible.length) { return false; }

  clearAutocompleteContainer();
  const container = document.getElementById('autocompleteContainer');
  const searchBar = document.getElementById('searchBar');
  const resultPage = page;
  const metadataList = Array.isArray(completions[3]) ? completions[3] : [];

  searchBar.classList.add('autocompleteActive');

  visible.forEach(({text: completion, index}) => {
    const metadata = metadataList[index];
    const link = document.createElement('a');
    link.classList.add('autocompleteLink');
    link.href = 'https://luxxle.com/' + resultPage + '?q=' +
      encodeURIComponent(completion);

    if (metadata && metadata[2]) {
      const imageDiv = document.createElement('div');
      imageDiv.style.backgroundImage =
        'url(' + getLuxxleImageProxyUrl(metadata[2]) + ')';
      imageDiv.classList.add('autocompleteImage');
      link.appendChild(imageDiv);

      const entityDiv = document.createElement('div');
      entityDiv.classList.add('autocompleteEntity');

      const nameDiv = document.createElement('div');
      nameDiv.textContent = metadata[0] || completion;
      nameDiv.classList.add('autocompleteName');
      entityDiv.appendChild(nameDiv);

      if (metadata[1]) {
        const descriptionDiv = document.createElement('div');
        descriptionDiv.textContent = metadata[1];
        descriptionDiv.classList.add('autocompleteDescription');
        entityDiv.appendChild(descriptionDiv);
      }

      link.appendChild(entityDiv);
    } else {
      link.appendChild(makeSearchIconSvg());
      link.appendChild(document.createTextNode(completion));
    }

    link.id = 'suggestion-' + container.childElementCount;
    link.setAttribute('role', 'option');
    link.setAttribute('aria-selected', 'false');
    container.appendChild(link);
  });

  document.getElementById('searchBox').setAttribute('aria-expanded', 'true');
  container.style.display = 'block';
  return true;
}

function renderMojoMatches(matches) {
  clearAutocompleteContainer();
  const container = document.getElementById('autocompleteContainer');
  const searchBar = document.getElementById('searchBar');
  const visible = (matches || []).filter(m => {
    if (m.isHidden || !m.isSearchType) { return false; }
    const url = (m.destinationUrl && m.destinationUrl.url) || '';
    return url.startsWith('https://luxxle.com/luxsearch?') && !new URL(url).searchParams.has('ai');
  }).slice(0, MAX_AUTOCOMPLETE_SUGGESTIONS);
  if (visible.length === 0) {
    searchBar.classList.remove('autocompleteActive');
    return;
  }
  searchBar.classList.add('autocompleteActive');

  visible.forEach(match => {
    const link = document.createElement('a');
    link.classList.add('autocompleteLink');

    // In modern Mojo JS bindings, String16 fields come through as plain
    // JS strings, and url.mojom.Url comes through as { url: string }.
    const contents = match.contents || '';
    const description = match.description || '';
    const destUrl = (match.destinationUrl && match.destinationUrl.url) || '';
    const swap = match.swapContentsAndDescription;
    const titleText = swap ? description : contents;
    const subText = swap ? contents : description;

    if (match.imageUrl) {
      // Entity suggestion â€” show image + name + description.
      const imageDiv = document.createElement('div');
      imageDiv.style.backgroundImage =
        'url(' + getLuxxleImageProxyUrl(match.imageUrl) + ')';
      if (match.imageDominantColor) {
        imageDiv.style.backgroundColor = match.imageDominantColor;
      }
      imageDiv.classList.add('autocompleteImage');
      link.appendChild(imageDiv);

      const entityDiv = document.createElement('div');
      entityDiv.classList.add('autocompleteEntity');
      const nameDiv = document.createElement('div');
      nameDiv.textContent = titleText;
      nameDiv.classList.add('autocompleteName');
      entityDiv.appendChild(nameDiv);
      if (subText) {
        const descDiv = document.createElement('div');
        descDiv.textContent = subText;
        descDiv.classList.add('autocompleteDescription');
        entityDiv.appendChild(descDiv);
      }
      link.appendChild(entityDiv);
    } else {
      link.appendChild(makeSearchIconSvg());
      link.appendChild(document.createTextNode(titleText));
    }

    link.href = page === 'luxsearch' ? destUrl : 'https://luxxle.com/luximages?q=' +
        encodeURIComponent(new URL(destUrl).searchParams.get('q') || titleText);
    link.id = 'suggestion-' + container.childElementCount;
    link.setAttribute('role', 'option');
    link.setAttribute('aria-selected', 'false');
    container.appendChild(link);
  });

  document.getElementById('searchBox').setAttribute('aria-expanded', 'true');
  container.style.display = 'block';
}

document.getElementById('searchBox').addEventListener("click", function(){ 
  getAutocomplete();
});

function checkSearchSubmission(event) {
  event.preventDefault(); // Prevent the default form submission
  validateForm(); // Validate Form
}


function validateForm() {
  // Check if we're in chat mode (index.php only)
  if (typeof window.currentMode !== 'undefined' && window.currentMode === "chat") {
    if (typeof window.submitChatMessage === 'function') {
      return window.submitChatMessage();
    }
  }

  const searchBox = document.getElementById("searchBox");
  const inputValue = searchBox.value.trim();

  if (inputValue === "") {
    alert("Input is empty.");
    return false;
  }

  const selected = document.querySelector('#autocompleteContainer a.selected');
  window.location.assign(selected ? selected.href :
      'https://luxxle.com/' + page + '?q=' + encodeURIComponent(inputValue));
  return false;
}

document.getElementById('searchForm').addEventListener('submit', checkSearchSubmission);
document.getElementById('searchBox').addEventListener('keydown', event => {
  if (event.isComposing || event.keyCode === 229) return;
  const input = event.currentTarget;
  if (event.key === 'Enter' && !event.shiftKey) {
    event.preventDefault();
    validateForm();
    return;
  }
  if (event.key === 'Escape') {
    if (document.querySelector('#autocompleteContainer a.selected')) input.value = lastQueryString;
    ++autocompleteRequestId;
    clearAutocompleteContainer();
    return;
  }
  if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
  const container = document.getElementById('autocompleteContainer');
  const rows = Array.from(container.querySelectorAll('a'));
  if (!rows.length || !container.getClientRects().length) return;
  event.preventDefault();
  const index = rows.findIndex(row => row.classList.contains('selected'));
  const next = event.key === 'ArrowDown' ? index + 1 : (index === -1 ? rows.length - 1 : index - 1);
  if (index >= 0) {
    rows[index].classList.remove('selected');
    rows[index].setAttribute('aria-selected', 'false');
    input.removeAttribute('aria-activedescendant');
  }
  if (!rows[next]) {
    input.value = lastQueryString;
    return;
  }
  rows[next].classList.add('selected');
  rows[next].setAttribute('aria-selected', 'true');
  input.setAttribute('aria-activedescendant', rows[next].id);
  input.value = new URL(rows[next].href).searchParams.get('q') || lastQueryString;
  rows[next].scrollIntoView({block: 'nearest'});
});

function showAutocompleteContainer() {
  // Don't show autocomplete in chat mode
  if(typeof window.currentMode !== 'undefined' && window.currentMode === "chat"){
    return;
  }
  if(document.getElementById("autocompleteContainer").hasChildNodes()){
      document.getElementById("searchBar").classList.add('autocompleteActive');
  }
  document.getElementById("autocompleteContainer").style.display = "block";
}
document.getElementById("searchBox").addEventListener("focus", showAutocompleteContainer);


function showDeleteSearchBarContentsButton() {
  // If value is not empty
  if (document.getElementById("searchBox").value == "") {
      // Hide the element
      document.getElementById("deleteSearchBarContentsButton").classList.remove("show");
  }else{
      // Otherwise show it
      document.getElementById("deleteSearchBarContentsButton").classList.add("show");
  }
}
document.getElementById("searchBox").addEventListener("keyup", showDeleteSearchBarContentsButton);

document.addEventListener('pointerdown', event => {
  if (document.getElementById('searchForm').contains(event.target)) return;
  ++autocompleteRequestId;
  clearAutocompleteContainer();
  hideSearchIcon();
});


//document.getElementById("searchBox").focus();

document.getElementById("searchBox").addEventListener('keypress' , function(){
  if(document.getElementById("searchBar").classList.contains("searchBoxInitial")){
      document.getElementById("searchBar").classList.remove("searchBoxInitial");
  }
  if(!document.getElementById("space").classList.contains("blurredBackground")){
      document.getElementById("space").classList.add("blurredBackground");
  }
  if(document.getElementById("searchBar").classList.contains("shimmer")){
      //document.getElementById("searchBar").classList.remove("shimmer");
  }
});

document.getElementById("searchBar").addEventListener('mouseover' , function(){
  if(document.getElementById("searchBar").classList.contains("searchBoxInitial")){
      document.getElementById("searchBar").classList.remove("searchBoxInitial");
  }
});

document.getElementById("searchBar").addEventListener('mouseout' , function(){
  if(document.getElementById("searchBox").value.length == 0){
      document.getElementById("searchBar").classList.add("searchBoxInitial");
  }
});	


document.getElementById("searchBar").addEventListener('click' , function(){
  if(!document.getElementById("space").classList.contains("blurredBackground")){
      document.getElementById("space").classList.add("blurredBackground");
  }
  if(document.getElementById("searchBar").classList.contains("shimmer")){
      //document.getElementById("searchBar").classList.remove("shimmer");
  }
});

document.addEventListener('click', (e) => {
  var e = document.getElementById(e.target.id);
  if(e !== null){
      var eid = e.id;
      if( (eid !== "searchBox") ){
          if(document.getElementById("space").classList.contains("blurredBackground")){
              document.getElementById("space").classList.remove("blurredBackground");
          }
          if(!document.getElementById("searchBar").classList.contains("shimmer")){
              //document.getElementById("searchBar").classList.add("shimmer");
          }
      }
  }else{
      if(document.getElementById("space").classList.contains("blurredBackground")){
          document.getElementById("space").classList.remove("blurredBackground");
      }
      if(!document.getElementById("searchBar").classList.contains("shimmer")){
          //document.getElementById("searchBar").classList.add("shimmer");
      }
  }
});



let newTabBackgroundRequestId = 0;
let newTabBackgroundUrl = '';
let newTabBackgroundRefreshId = 0;
const newTabBackgroundMedia = window.matchMedia('(max-width: 1023px)');

function applyNewTabBackground(backgroundCookieValue, backgroundsEnabled = true) {
  const requestId = ++newTabBackgroundRequestId;
  const space = document.getElementById('space');
  var background = null;
  if (backgroundCookieValue) {
    try {
      background = JSON.parse(decodeURIComponent(backgroundCookieValue));
    } catch (e) {
      console.log("Error parsing background cookie: ", e);
    }
  }

  space.classList.toggle('backgroundsDisabled', !backgroundsEnabled);
  var src = backgroundsEnabled && background &&
      (newTabBackgroundMedia.matches && background.staticBackgroundUrlSmall ||
       background.staticBackgroundUrlLarge);
  var proxiedSrc = getLuxxleImageProxyUrl(src);
  space.classList.toggle('backgroundFallback', backgroundsEnabled && !proxiedSrc);
  if (!proxiedSrc) {
    newTabBackgroundUrl = '';
    space.replaceChildren();
    space.style.removeProperty('background-image');
    return;
  }
  if (proxiedSrc === newTabBackgroundUrl) { return; }

  var image = new Image();
  image.alt = '';
  image.decoding = 'async';
  image.className = 'spaceCustomBackground dailyBackgroundImage';
  const useFallback = function() {
    if (requestId === newTabBackgroundRequestId && !newTabBackgroundUrl) {
      space.classList.toggle('backgroundFallback', true);
    }
  };
  image.addEventListener('error', useFallback);
  image.addEventListener('load', async function() {
    try {
      await image.decode();
    } catch (e) {
      useFallback();
      return;
    }
    if (requestId !== newTabBackgroundRequestId) { return; }

    space.classList.toggle('backgroundFallback', false);
    space.style.removeProperty('background-image');
    space.replaceChildren(image);
    newTabBackgroundUrl = proxiedSrc;
  });
  image.src = proxiedSrc;
}

function getLuxxleImageProxyUrl(src) {
  var imageUrl = typeof src === 'string' ? src : (src && src.url) || '';
  if (!imageUrl) { return ''; }

  try {
    imageUrl = new URL(imageUrl, 'https://luxxle.com/').href;
  } catch (e) {
    return '';
  }

  var path = imageUrl.split('?')[0].toLowerCase();
  var extension = 'jpg';
  if (path.endsWith('.png')) {
    extension = 'png';
  } else if (path.endsWith('.webp')) {
    extension = 'webp';
  } else if (path.endsWith('.svg')) {
    extension = 'svg';
  } else if (path.endsWith('.jpeg')) {
    extension = 'jpg';
  }

  return 'luxxle-image/' + encodeURIComponent(imageUrl) + '/image.' + extension;
}

function refreshNewTabBackground() {
  const refreshId = ++newTabBackgroundRefreshId;
  chrome.cookies.get({ url: "https://luxxle.com/", name: 'background' },
  function (cookie) {
    chrome.cookies.get({ url: "https://luxxle.com/", name: 'preferences' },
    function (preferenceCookie) {
      if (refreshId !== newTabBackgroundRefreshId) { return; }
      let enabled = true;
      try {
        const value = preferenceCookie &&
            JSON.parse(decodeURIComponent(preferenceCookie.value));
        enabled = !value || value.backgroundImages !== 'off';
      } catch (e) {
        // Invalid preferences leave the theme background until an image is ready.
      }
      if (getLuxxleInitialTorData()) {
        applyNewTabBackground(null, false);
        return;
      }
      const device = navigator.userAgentData?.mobile ? 'mobile' : 'desktop';
      document.documentElement.dataset.backgroundDevice = device;
      let background;
      if (cookie?.value) {
        try {
          background = JSON.parse(decodeURIComponent(cookie.value));
        } catch {
          // A damaged cookie falls back to the homepage calendar.
        }
      }
      const now = new Date();
      if (!background || background.todaysDate) {
        const fromToday = background?.todaysDate === luxxleHomeDay(now);
        const size = device === 'mobile' ? 'staticBackgroundUrlSmall' : 'staticBackgroundUrlLarge';
        background = {staticBackgroundUrlLarge: (fromToday && background[size]) || luxxleHomePoster(device, now)};
      }
      applyNewTabBackground(encodeURIComponent(JSON.stringify(background)), enabled);
    });
  });
}

document.addEventListener('DOMContentLoaded', refreshNewTabBackground);
window.addEventListener('focus', refreshNewTabBackground);
document.addEventListener('visibilitychange', function() {
  if (!document.hidden) { refreshNewTabBackground(); }
});
newTabBackgroundMedia.addEventListener('change', refreshNewTabBackground);
async function initializeNewTabSites() {
  const el = id => document.getElementById(id);
  const row = el('topSitesWrapper');
  const popup = el('sitesPopup'), dialog = el('sitesDialog');
  const form = el('favoriteForm'), name = el('favoriteName'), url = el('favoriteUrl');
  let state, editing = '', busy = false, generation = 0, dragURL = '', returnFocus;
  let expanded = localStorage.getItem('ntp-top-sites-expanded') === 'true';
  const icon = key => {
    const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    svg.setAttribute('viewBox', '0 0 24 24'); svg.setAttribute('aria-hidden', 'true');
    const use = document.createElementNS(svg.namespaceURI, 'use');
    use.setAttribute('href', '#sites-icon-' + key); svg.append(use); return svg;
  };
  function normalize(value) {
    const text = String(value || '').trim();
    if (!text || /\s/.test(text)) return '';
    try {
      const u = new URL(/^[a-z][a-z\d+.-]*:\/\//i.test(text) ? text : 'https://' + text);
      return ['https:', 'http:'].includes(u.protocol) && !u.username && !u.password ? u.href : '';
    } catch { return ''; }
  }
  function legacy(key) {
    try { return JSON.parse(localStorage.getItem(key)); } catch { return null; }
  }
  function button(label, symbol, click, text = false) {
    const b = document.createElement('button');
    b.type = 'button'; b.title = label; b.setAttribute('aria-label', label);
    b.append(icon(symbol));
    if (text) { const span = document.createElement('span'); span.textContent = label; b.append(span); }
    b.addEventListener('click', click); return b;
  }
  let noticeTimer;
  function announce(message) {
    clearTimeout(noticeTimer); el('sitesStatus').textContent = message;
    noticeTimer = setTimeout(() => { el('sitesStatus').textContent = ''; }, 4000);
  }
  async function request(action, data = {}) {
    const sequence = ++generation;
    try {
      const result = await luxxleSendWithPromise('luxxleSites', action, data);
      if (sequence !== generation || !result) return false;
      state = result; render();
      if (!state.ok) {
        announce(action === 'dismiss' ? 'Could not remove this site. Please try again.' :
          'Could not save. Check for an existing favorite with that address.');
      }
      return state.ok;
    } catch {
      announce('Could not save your changes. Please try again.');
      return false;
    }
  }
  async function mutate(action, data) {
    if (busy) return false;
    busy = true; el('favoriteSave').disabled = true;
    try { return await request(action, data); }
    finally { busy = false; validate(); }
  }
  function closeMenu() { if (popup.matches(':popover-open')) popup.hidePopover(); }
  function openEditor(site = null) {
    closeMenu(); returnFocus = document.activeElement;
    editing = site?.url || ''; form.reset();
    name.value = site?.title || ''; url.value = site?.url || '';
    el('sitesHeading').textContent = site ? 'Edit favorite' : 'Add favorite';
    el('favoriteSave').textContent = site ? 'Save changes' : 'Add favorite';
    el('favoriteError').textContent = ''; url.setCustomValidity('');
    validate(); dialog.showModal(); name.focus();
  }
  function validate() {
    const valid = Boolean(name.value.trim() && normalize(url.value));
    el('favoriteSave').disabled = busy || !valid;
  }
  function showMenu(anchor, site = null, index = -1) {
    closeMenu(); popup.replaceChildren();
    const addItem = (label, symbol, fn, disabled = false) => {
      const b = button(label, symbol, async () => {
        closeMenu(); if (!busy) await fn();
      }, true);
      b.setAttribute('role', 'menuitem'); b.disabled = disabled; popup.append(b);
    };
    const separator = () => {
      const hr = document.createElement('hr'); hr.setAttribute('role', 'separator'); popup.append(hr);
    };
    if (site && !state.favorites) {
      addItem('Remove from top sites', 'trash', async () => {
        if (await mutate('dismiss', {url:site.url})) announce('Site removed');
      });
    } else if (site) {
      addItem('Edit favorite', 'edit-pencil', () => openEditor(site));
      addItem('Move earlier', 'arrow-left', () => mutate('move', {url:site.url, position:index-1}), index === 0);
      addItem('Move later', 'arrow-right', () => mutate('move', {url:site.url, position:index+1}), index === state.sites.length-1);
      separator();
      addItem('Remove favorite', 'trash', async () => {
        if (await mutate('remove', {url:site.url})) announce('Favorite removed');
      });
    } else {
      addItem('Add favorite', 'browser-add', async () => {
        if (!state.visible && !await mutate('settings', {visible:true})) return;
        openEditor();
      }, !state.canAdd);
      if (state.visible && state.sites.length > 6) {
        addItem(expanded ? 'Show fewer sites' : 'Show more sites', expanded ? 'contract' : 'expand', () => {
          expanded = !expanded; localStorage.setItem('ntp-top-sites-expanded', String(expanded)); render();
        });
      }
      separator();
      addItem(state.favorites ? 'Show frequently visited' : 'Show favorites',
        state.favorites ? 'history' : 'star-outline',
        () => mutate('settings', {favorites:!state.favorites, visible:true}));
      separator();
      addItem(state.visible ? 'Hide sites' : 'Show sites', state.visible ? 'eye-off' : 'star-outline',
        () => mutate('settings', {visible:!state.visible}));
    }
    const rect = anchor.getBoundingClientRect();
    popup.showPopover();
    const bounds = popup.getBoundingClientRect();
    const x = Math.max(12, Math.min(rect.right-bounds.width, innerWidth-bounds.width-12));
    const y = rect.bottom+bounds.height+12 <= innerHeight ? rect.bottom+8 :
      Math.max(12, rect.top-bounds.height-8);
    popup.style.left = x + 'px'; popup.style.top = y + 'px';
    popup.querySelector('button:not(:disabled)')?.focus();
  }
  popup.addEventListener('keydown', event => {
    const items = [...popup.querySelectorAll('button:not(:disabled)')];
    const i = items.indexOf(document.activeElement);
    let next;
    if (event.key === 'ArrowDown') next = (i+1)%items.length;
    if (event.key === 'ArrowUp') next = (i+items.length-1)%items.length;
    if (event.key === 'Home') next = 0;
    if (event.key === 'End') next = items.length-1;
    if (next !== undefined) { event.preventDefault(); items[next]?.focus(); }
  });
  function render() {
    row.hidden = false;
    row.replaceChildren();
    const settings = button('Favorite sites options','more-vertical',()=>showMenu(settings));
    settings.className = 'sitesMore'; settings.setAttribute('aria-haspopup','menu');
    if (!state.visible) {
      row.append(settings);
      return;
    }
    const grid = document.createElement('div'); grid.className = 'sitesGrid';
    const shown = expanded ? state.sites : state.sites.slice(0,6);
    shown.forEach((site, i) => {
      const title = site.title || new URL(site.url).hostname;
      const item = document.createElement('div'); item.className = 'siteItem';
      const tile = document.createElement('a'); tile.className = 'topSite';
      tile.href = site.url; tile.title = title; tile.setAttribute('aria-label', title);
      const surface = document.createElement('span'); surface.className = 'topSiteIcon';
      const img = document.createElement('img'); img.alt = ''; img.width = 28; img.height = 28;
      img.onerror = () => { surface.textContent = Array.from(title)[0]; };
      img.src = 'chrome://favicon2/?size=32&pageUrl=' + encodeURIComponent(site.url); surface.append(img);
      const caption = document.createElement('span'); caption.className = 'siteLabel'; caption.textContent = title;
      tile.append(surface,caption); item.append(tile); grid.append(item);
      const edit = button('Options for ' + title, 'more-vertical', () => showMenu(edit,site,i));
      edit.className = 'siteOptions'; edit.setAttribute('aria-haspopup','menu'); item.append(edit);
      item.addEventListener('contextmenu', e => {e.preventDefault();showMenu(edit,site,i);});
      if (!state.favorites) return;
      item.draggable = true;
      item.addEventListener('dragstart', e => {
        if (busy) {e.preventDefault();return;}
        dragURL = site.url; e.dataTransfer.setData('text/plain',site.url);
        e.dataTransfer.effectAllowed = 'move'; item.classList.add('dragging'); closeMenu();
      });
      item.addEventListener('dragend', () => {
        dragURL = ''; row.querySelectorAll('.dragging,.dropTarget').forEach(n=>n.classList.remove('dragging','dropTarget'));
      });
      item.addEventListener('dragover', e => {
        if (!dragURL || dragURL === site.url) return;
        e.preventDefault(); e.dataTransfer.dropEffect = 'move'; item.classList.add('dropTarget');
      });
      item.addEventListener('dragleave', e => { if (!item.contains(e.relatedTarget)) item.classList.remove('dropTarget'); });
      item.addEventListener('drop', async e => {
        e.preventDefault(); item.classList.remove('dropTarget');
        const source = dragURL; dragURL = '';
        if (source && source !== site.url && await mutate('move',{url:source,position:i})) announce('Favorite moved');
      });
    });
    if (state.canAdd && (state.favorites || !shown.length)) {
      const add = button('Add favorite', 'browser-add', () => openEditor(), true);
      add.className = 'siteAdd'; grid.append(add);
    }
    if (grid.childElementCount) row.append(grid);
    row.append(settings);
  }
  const old = legacy('customTopSites');
  const migration = {links:Array.isArray(old) ? old.filter(x=>x && typeof x.url === 'string')
    .map(x=>({url:normalize(x.url),title:typeof x.title === 'string' ? x.title : ''})) : []};
  for (const [key,dst] of [['showTopSites','visible'],['onlyShowCustomTopSites','favorites']]) {
    const value = legacy(key); if (typeof value === 'boolean') migration[dst] = value;
  }
  if (!await request('init',migration)) return;
  el('sitesDone').onclick = el('editCancel').onclick = () => dialog.close();
  dialog.addEventListener('click',e=>{
    if(e.target !== dialog) return;
    const r=dialog.getBoundingClientRect();
    if(e.clientX<r.left || e.clientX>r.right || e.clientY<r.top || e.clientY>r.bottom) dialog.close();
  });
  dialog.addEventListener('close', () => {
    if (returnFocus?.isConnected) returnFocus.focus();
    else row.querySelector('.siteAdd,.sitesMore')?.focus();
  });
  name.oninput = url.oninput = () => {el('favoriteError').textContent='';validate();};
  form.onsubmit = async e => {
    e.preventDefault(); const address=normalize(url.value), title=name.value.trim();
    if (busy || !address || !title) return;
    if(await mutate(editing ? 'edit':'add',{url:editing || address,newUrl:address,title})) {
      dialog.close(); announce(editing ? 'Favorite updated':'Favorite added');
    } else {
      el('favoriteError').textContent='Could not save. This address may already be in Favorites.';
    }
  };
  window.addEventListener('resize',closeMenu);
  window.addEventListener('focus',()=>{if(!busy && !dialog.open && !popup.matches(':popover-open')) request('read');});
  document.addEventListener('visibilitychange',()=>{if(!document.hidden && !busy && !dialog.open) request('read');});
}
initializeNewTabSites().catch(error=>console.error('New tab sites unavailable',error));

// Search/Chat Toggle Functionality
window.currentMode = "search";

// Function to handle chat submission
window.submitChatMessage = function() {
  const searchBox = document.getElementById("searchBox");
  const inputValue = searchBox.value.trim();

  if (inputValue === "") {
    alert("Input is empty.");
    return false;
  }

  // Check character limit (20000 characters for chat mode)
  if (inputValue.length > 20000) {
    if (typeof showSearchQueryTooLongPopup !== 'undefined') {
      showSearchQueryTooLongPopup();
    }
    return false;
  }

  const encodedPrompt = encodeURIComponent(inputValue);
  window.location.href = `https://luxxle.com/luxchat?prompt=${encodedPrompt}`;
  return false;
};

// Limits for each mode
const SEARCH_MODE_CHAR_LIMIT = 2000;
const SEARCH_MODE_WORD_LIMIT = 32;
const CHAT_MODE_CHAR_LIMIT = 20000;

function switchToSearchMode() {
  window.currentMode = "search";
  document.getElementById("toggleSearchButton").classList.add("active");
  document.getElementById("toggleChatButton").classList.remove("active");
  document.getElementById("searchBarWrapper").classList.remove("chatMode");

  // Update placeholder text
  document.getElementById("searchBox").placeholder = languageStrings[language]["search"] || "Search";

  // Update maxlength for search mode
  document.getElementById("searchBox").maxLength = SEARCH_MODE_CHAR_LIMIT;

  // Clear and hide autocomplete
  if(document.getElementById("autocompleteContainer")) {
    clearAutocompleteContainer();
  }

  // Add background blur animation
  if(document.getElementById("space") && !document.getElementById("space").classList.contains("blurredBackground")){
    document.getElementById("space").classList.add("blurredBackground");
  }

  // Focus the search box
  document.getElementById("searchBox").focus();
}

function switchToChatMode() {
  ++autocompleteRequestId;
  window.currentMode = "chat";
  document.getElementById("toggleChatButton").classList.add("active");
  document.getElementById("toggleSearchButton").classList.remove("active");
  document.getElementById("searchBarWrapper").classList.add("chatMode");

  // Update placeholder text
  document.getElementById("searchBox").placeholder = "Ask anything";

  // Update maxlength for chat mode
  document.getElementById("searchBox").maxLength = CHAT_MODE_CHAR_LIMIT;

  // Clear and hide autocomplete
  if(document.getElementById("autocompleteContainer")) {
    clearAutocompleteContainer();
  }
  if(document.getElementById("searchBar")) {
    document.getElementById("searchBar").classList.remove('autocompleteActive');
  }

  // Add background blur animation
  if(document.getElementById("space") && !document.getElementById("space").classList.contains("blurredBackground")){
    document.getElementById("space").classList.add("blurredBackground");
  }

  // Focus the search box
  document.getElementById("searchBox").focus();
}

// Wait for page to fully load before setting up event listeners
window.addEventListener('DOMContentLoaded', function() {
  // Add click event listener to chat button
  document.getElementById("luxChatButtonIndex").addEventListener("click", function(e) {
    e.preventDefault();
    window.submitChatMessage();
  });

  // Toggle button event listeners
  document.getElementById("toggleSearchButton").addEventListener("click", switchToSearchMode);
  document.getElementById("toggleChatButton").addEventListener("click", switchToChatMode);
});

const homeAccountButton = document.getElementById('homeAccount');
const homeAccountName = document.getElementById('homeAccountName');
const homeAccountEmail = document.getElementById('homeAccountEmail');
const homePortraits = Array.from(document.querySelectorAll('[data-avatar]'), element =>
  ({element, fallback: element.firstElementChild.cloneNode(true)}));
let homeAccountRequest = 0;

async function refreshHomeAccount() {
  const request = ++homeAccountRequest;
  const data = await luxxleSendWithPromise('getLuxxleHomeAccount').catch(() => ({}));
  if (request !== homeAccountRequest) return;
  const hasAccount = Boolean(data.signedIn || data.websiteAccount);
  homeAccountButton.hidden = !hasAccount;
  document.getElementById('accountsLoginBlack').hidden = hasAccount;
  document.querySelector('.searchAccountSignIn').hidden = hasAccount;
  document.querySelectorAll('[data-account-only]').forEach(link => link.hidden = !hasAccount);
  homeAccountName.textContent = data.name || (hasAccount ? languageStrings[language].account || 'Account' :
      languageStrings[language].signIn || 'Sign in');
  homeAccountEmail.textContent = data.email || '';
  homeAccountEmail.hidden = !data.email;
  for (const {element, fallback} of homePortraits) {
    if (hasAccount) {
      const photo = document.createElement('img');
      photo.alt = '';
      photo.className = 'searchProfileImage';
      photo.src = data.photo?.startsWith('data:image/png;base64,') ? data.photo : 'assets/images/defaultuser.png';
      element.replaceChildren(photo);
    } else {
      element.replaceChildren(fallback.cloneNode(true));
    }
  }
}
document.addEventListener('visibilitychange', () => {
  if (!document.hidden) refreshHomeAccount();
});
window.addEventListener('pageshow', refreshHomeAccount);

document.querySelectorAll('[data-search-panel="searchAccountPanel"]').forEach(button => {
  button.addEventListener('click', refreshHomeAccount);
});

const imagesButton = document.getElementById('changeSearchToImagesButtonLink');
const firstWord = document.getElementById('firstword');
const regularMessage = Array.from(firstWord.childNodes, node => node.cloneNode(true));
const regularPlaceholder = document.getElementById('searchBox').placeholder;
imagesButton.addEventListener('click', event => {
  event.preventDefault();
  const images = page !== 'luximages';
  page = images ? 'luximages' : 'luxsearch';
  switchToSearchMode();
  document.getElementById('searchForm').action = 'https://luxxle.com/' + page;
  imagesButton.setAttribute('aria-pressed', String(images));
  const labels = languageStrings[language];
  imagesButton.textContent = images ? labels.search : labels.images || 'Images';
  firstWord.replaceChildren(...(images ? [labels.luxxleImages || 'Luxxle Images'] :
      regularMessage.map(node => node.cloneNode(true))));
  document.getElementById('searchBox').placeholder = images ? labels.searchForImages || 'Search for images' : regularPlaceholder;
  getAutocomplete();
});

document.getElementById('hideFullscreenAutocompleteButton').addEventListener('click', () => {
  clearAutocompleteContainer();
  document.getElementById('searchBox').blur();
});
