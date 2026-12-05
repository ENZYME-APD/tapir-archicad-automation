/* The Support page (/support/): points its give buttons at the donation service.

   The addresses are in the page's HTML, on #give-links: data-once (a coffee, once) and
   data-monthly (every month). For each one that is set, the [data-give] button of that kind gets the
   address and is shown, and its [data-give-fallback] button (an e-mail to the project) is hidden.
   One that is empty or still the placeholder (ADD-DONATION-LINK-HERE) leaves the e-mail button,
   so a card never links to nowhere. Only https addresses are used. */
(function () {
    'use strict';

    function start () {
        var section = document.getElementById ('give-links');
        if (!section) {
            return;
        }
        ['once', 'monthly'].forEach (function (kind) {
            var url = (section.getAttribute ('data-' + kind) || '').trim ();
            if (!/^https:\/\/\S+$/.test (url)) {
                return;
            }
            var link = section.querySelector ('[data-give="' + kind + '"]');
            var fallback = section.querySelector ('[data-give-fallback="' + kind + '"]');
            if (!link) {
                return;
            }
            link.href = url;
            link.hidden = false;
            if (fallback) {
                fallback.hidden = true;
            }
        });
    }

    if (document.readyState === 'loading') {
        document.addEventListener ('DOMContentLoaded', start);
    } else {
        start ();
    }
}) ();
