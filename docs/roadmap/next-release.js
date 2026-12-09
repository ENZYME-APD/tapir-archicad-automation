/* The Roadmap page's "Coming on Monday" (/roadmap/#next): what the next weekly release brings. It reads
   next-release.json from the site-data branch, which .github/workflows/site_data.yml writes every hour with
   tools/release_notes.py --json:
       {"version": 1, "since": "2.1.0", "next": {"version": "2.2.0", "kind": "minor"} or null, "date": "YYYY-MM-DD",
        "groups": [{"key": "archicad" | "scripts" | "grasshopper" | "commands",
                    "lines": [{"text", "highlight"}, ...], "count": n}, ...],
        "fixes": [text, ...], "newScripts": [name, ...],
        "newCommands": [{"group", "names": [name, ...]}, ...]}
   next is the version the release will carry, worked out as the release does (null when it cannot be told):
   the section names it in its eyebrow and its text. One card per group (its counts: new scripts, components
   or commands and its lines; its title and its lines, the highlights in bold and first), one for the fixes;
   a card shows SHOWN lines and folds the rest under "Show 25 more" (a details.reveal), and the cards flow
   down two columns (.two.cascade), so a long card leaves no gap beside a short one. The
   lines are the release notes' own, in English; every text around them is in the page's HTML and translated
   like the rest of the page (assets/i18n/README.md), so the section is filled once the translation is
   applied (TapirI18n.ready). Anything missing or not as expected leaves the section hidden; a file with no
   line at all shows the section with its "nothing listed yet" sentence and no cards. */
(function () {
    'use strict';

    var URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/next-release.json';
    var KEYS = ['archicad', 'scripts', 'grasshopper', 'commands'];
    var COUNT_WORD = { scripts: 'script', grasshopper: 'component', commands: 'command' };
    var DATE_PATTERN = /^\d{4}-\d{2}-\d{2}$/;
    var VERSION_PATTERN = /^\d+\.\d+\.\d+$/;
    // The lines a card shows; the rest are folded under "Show 25 more", so a week of many changes stays a
    // page to read. A single line more is shown rather than folded.
    var SHOWN = 5;

    function byId (id) { return document.getElementById (id); }
    function isString (value) { return typeof value === 'string' && value.length > 0; }

    function format (text, values) {
        return text.replace (/\{(\w+)\}/g, function (match, key) {
            return Object.prototype.hasOwnProperty.call (values, key) ? values[key] : match;
        });
    }

    function counted (holder, word, count) {
        return format (holder.getAttribute ('data-' + word + (count === 1 ? '-one' : '-many')), { count: count.toLocaleString (language ()) });
    }

    function language () {
        return document.documentElement.lang || 'en';
    }

    function formatDate (date) {
        var parts = date.split ('-');
        var day = new Date (Date.UTC (Number (parts[0]), Number (parts[1]) - 1, Number (parts[2])));
        try {
            return day.toLocaleDateString (language (), { weekday: 'long', day: 'numeric', month: 'long', timeZone: 'UTC' });
        } catch (e) {
            return date;
        }
    }

    function card (who, title, items) {
        var article = document.createElement ('article');
        article.className = 'way';
        var tagline = document.createElement ('span');
        tagline.className = 'who';
        tagline.textContent = who;
        var heading = document.createElement ('h3');
        heading.textContent = title;
        article.appendChild (tagline);
        article.appendChild (heading);
        // The highlights first, so the bold lines are never the folded ones.
        items = items.filter (function (item) { return item.highlight; }).concat (items.filter (function (item) { return !item.highlight; }));
        var shown = items.length > SHOWN + 1 ? items.slice (0, SHOWN) : items;
        if (shown.length) {
            article.appendChild (lines (shown));
        }
        if (shown.length < items.length) {
            var details = document.createElement ('details');
            details.className = 'reveal';
            var summary = document.createElement ('summary');
            var label = document.createElement ('span');
            label.textContent = counted (byId ('next-groups'), 'more', items.length - shown.length);
            summary.appendChild (label);
            details.appendChild (summary);
            details.appendChild (lines (items.slice (shown.length)));
            article.appendChild (details);
        }
        return article;
    }

    function lines (items) {
        var list = document.createElement ('ul');
        items.forEach (function (item) {
            var line = document.createElement ('li');
            if (item.highlight) {
                var strong = document.createElement ('strong');
                strong.textContent = item.text;
                line.appendChild (strong);
            } else {
                line.textContent = item.text;
            }
            list.appendChild (line);
        });
        return list;
    }

    function show (data) {
        var holder = byId ('next-groups');
        if (!holder || !data || data.version !== 1 || !isString (data.since) || !DATE_PATTERN.test (data.date || '') ||
                !Array.isArray (data.groups) || !Array.isArray (data.fixes)) {
            return;
        }
        var cards = [];
        data.groups.forEach (function (group) {
            if (!group || KEYS.indexOf (group.key) === -1 || !Array.isArray (group.lines)) {
                return;
            }
            var items = group.lines.filter (function (line) { return line && isString (line.text); })
                .map (function (line) { return { text: line.text, highlight: line.highlight === true }; });
            if (group.key === 'scripts' && Array.isArray (data.newScripts)) {
                data.newScripts.filter (isString).forEach (function (name) { items.push ({ text: name, highlight: false }); });
            }
            var count = typeof group.count === 'number' && group.count > 0 ? group.count : 0;
            if (!items.length && !count) {
                return;
            }
            // "3 new commands · 21 changes": what it adds, then how many lines the notes give it.
            var counts = [];
            if (count) {
                counts.push (counted (holder, COUNT_WORD[group.key], count));
            }
            var changes = group.lines.filter (function (line) { return line && isString (line.text); }).length;
            if (changes) {
                counts.push (counted (holder, 'change', changes));
            }
            var who = counts.length ? counts.join (' \u00b7 ') : holder.getAttribute ('data-changed');
            var article = card (who, holder.getAttribute ('data-' + group.key), items);
            if (group.key === 'commands' && Array.isArray (data.newCommands) && data.newCommands.length) {
                // The new commands by name, per command group, folded: the command reference says what each does.
                var details = document.createElement ('details');
                details.className = 'reveal';
                var summary = document.createElement ('summary');
                var label = document.createElement ('span');
                label.textContent = holder.getAttribute ('data-command-list');
                summary.appendChild (label);
                details.appendChild (summary);
                var list = document.createElement ('ul');
                data.newCommands.forEach (function (entry) {
                    if (!entry || !isString (entry.group) || !Array.isArray (entry.names)) {
                        return;
                    }
                    var line = document.createElement ('li');
                    var name = document.createElement ('strong');
                    name.textContent = entry.group + ': ';
                    line.appendChild (name);
                    line.appendChild (document.createTextNode (entry.names.filter (isString).join (', ')));
                    list.appendChild (line);
                });
                details.appendChild (list);
                article.appendChild (details);
            }
            cards.push (article);
        });
        var fixes = data.fixes.filter (isString);
        if (fixes.length) {
            cards.push (card (counted (holder, 'fix', fixes.length), holder.getAttribute ('data-fixed'),
                fixes.map (function (text) { return { text: text, highlight: false }; })));
        }
        // Nothing listed yet (just after a release, or only changes without a line for the notes): the
        // section says so rather than vanishing, so the page never looks broken.
        cards.forEach (function (article) { holder.appendChild (article); });
        holder.hidden = !cards.length;
        var next = data.next && VERSION_PATTERN.test (data.next.version || '') ? data.next.version : '';
        var when = byId ('next-when');
        when.textContent = format (when.getAttribute ((cards.length ? 'data-text' : 'data-empty') + (next ? '-next' : '')),
            { version: data.since, next: next, date: formatDate (data.date) });
        if (next) {
            // "Coming next · 2.3.0": the version is the same in every language.
            var eyebrow = byId ('next-dim').querySelector ('span');
            eyebrow.textContent = eyebrow.textContent + ' \u00b7 ' + next;
        }
        byId ('next-release').hidden = false;
        byId ('next-dim').hidden = false;
    }

    function start () {
        if (!window.TapirData) {
            return;
        }
        window.TapirData.read (URL, 'json').then (show, function () {});
    }

    function ready () {
        if (window.TapirI18n && typeof window.TapirI18n.ready === 'function') {
            window.TapirI18n.ready (start);
        } else {
            start ();
        }
    }

    if (document.readyState === 'loading') {
        document.addEventListener ('DOMContentLoaded', ready);
    } else {
        ready ();
    }
}) ();
