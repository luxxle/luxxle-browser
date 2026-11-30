(() => {
    'use strict';
    const panels = Array.from(document.querySelectorAll('.searchNavigationPanel'));
    if (!panels.length) return;
    const profileImages = Array.from(document.querySelectorAll('.searchNavigation .searchProfileImage, .searchNavigationPanel .searchProfileImage'));
    profileImages.forEach(img => {
        const fallback = () => {
            if (img.getAttribute('src') !== img.dataset.altSrc) img.src = img.dataset.altSrc;
        };
        img.addEventListener('error', fallback);
        if (img.complete && !img.naturalWidth) fallback();
    });
    let returnFocus = null;
    function syncExpanded() {
        document.querySelectorAll('[data-search-panel]').forEach(button => {
            const panel = document.getElementById(button.dataset.searchPanel);
            button.setAttribute('aria-expanded', String(!!panel && panel.open));
        });
    }
    function closePanels() {
        panels.forEach(panel => { if (panel.open) panel.close(); });
        syncExpanded();
    }
    document.querySelectorAll('[data-search-panel]').forEach(button => {
        button.addEventListener('click', () => {
            const panel = document.getElementById(button.dataset.searchPanel);
            if (!panel) return;
            const wasOpen = panel.open;
            if (!button.closest('.searchNavigationPanel')) returnFocus = button;
            closePanels();
            if (!wasOpen) {
                panel.showModal();
                // Account opened from the app grid returns to the header launcher.
                panel.querySelector('button, a').focus();
            }
            syncExpanded();
        });
    });
    panels.forEach(panel => {
        const closeButton = panel.querySelector('[data-search-close]');
        if (closeButton) closeButton.addEventListener('click', closePanels);
        panel.addEventListener('keydown', event => {
            if (event.key !== 'Tab') return;
            const controls = Array.from(panel.querySelectorAll('button, a[href]')).filter(item => !item.disabled && item.getClientRects().length);
            const first = controls[0];
            const last = controls[controls.length - 1];
            if (event.shiftKey && document.activeElement === first) {
                event.preventDefault();
                last.focus();
            } else if (!event.shiftKey && document.activeElement === last) {
                event.preventDefault();
                first.focus();
            }
        });
        panel.addEventListener('click', event => {
            const bounds = panel.getBoundingClientRect();
            if (event.target === panel && (event.clientX < bounds.left || event.clientX > bounds.right || event.clientY < bounds.top || event.clientY > bounds.bottom)) closePanels();
        });
        panel.addEventListener('close', () => {
            syncExpanded();
            if (!panels.some(item => item.open) && returnFocus) returnFocus.focus();
        });
    });
})();
