/* The Downloads page (/downloads/): the counter of all downloads, the figures, the chart of downloads
   a day, the releases table, and the downloads per kind of file, per Archicad version and per Tapir
   version (release). It reads downloads.json from the
   site-data branch on raw.githubusercontent.com, written every hour by
   tools/generate_download_data.py (.github/workflows/site_data.yml), its history one snapshot a day;
   the "daily" file below is this file, whatever hour it was written:
       {"version": 1, "generatedAt": "2026-12-05T03:17:00Z",
        "releases": [{"tag": "2.1.0", "published": "2026-12-03T07:35:00Z",
                      "files": {"TapirAddOn_AC29_Win": 812, "TapirInstaller_Win": 774, ...}}, ...],
        "history": [{"date": "2026-12-05", "total": 105230, "files": {...}}, ...]}
   releases are oldest first, each with when it was published (a date alone in an older file) and
   its downloads per kind of file (the file name without its
   extension, a version in it written "<version>"); history holds the sums of all releases, one
   snapshot a day. A kind with "_Win" in it counts for Windows, "_Mac" for the Mac.
   The Mac Add-On downloads of the releases since 7 Dec 2026 beyond the usual share of their Mac
   installer downloads are fetched automatically and left out (AUTOMATED_SINCE, leaveOut); the line
   #download-left-out under the counter says how many.

   GitHub keeps only a running total per file, so the chart has two kinds of steps. Before the
   second snapshot of history, each release is one step from the day it was published to the day
   the next one was (the newest: to generatedAt), at its downloads divided by those days, at least
   one: the average of the release that was newest then. Between two snapshots, the step is the
   change of the sums over the days between them (a sum that fell counts as 0). The read-out snaps
   to a step: the pointer or a finger, the Left/Right arrow keys, Home and End; Esc, or a tap or click
   elsewhere, hides it, and it rests on the latest step when the page opens.

   Live: while the page is open and in view, the counter, the figures, the table and the downloads per
   file, per Archicad version and per Tapir version follow GitHub's own count, read from its releases
   API (LIVE_URL): at once, again SECOND_READ later, then every LIVE_EVERY ms; the chart stays on the
   daily steps. The counter is an odometer, its digits rolling to each new number. It starts from the
   last count this browser read live (SEEN_KEY), when that is newer than the file, so a reload
   goes on from the number shown before. A jump of more than DRIP_MOST (a first visit, or one long after
   the last, or when the hourly file was missed for a while) is shown at once, the digits rolling to it, as
   counting through thousands of numbers would show downloads that did not happen then; the downloads a
   later read finds are ticked in one at a time over the time until the next read (dripTo), like a live
   subscriber count, so it lags GitHub by at most one read and never shows a number GitHub has not
   counted. Every other number moves in step with the counter (wayTo, follow): its
   share of the new downloads the counter has shown so far, so they all add up to the counter, and a
   count that changed lights up for a moment (setCount). A browser that is not signed in may make 60 calls an hour to GitHub's API, from its
   address, and every call counts, a 304 too (GitHub leaves out only a 304 to a request with an
   Authorization header), so a read is made about 30 times an hour: two tabs, or a few readers behind
   one address, reach the limit's last LIVE_RESERVE calls and wait. When few calls are left, or a read
   is refused, the page waits until GitHub's limit resets, and shows the daily numbers meanwhile. The
   newest 100 releases are read live, the older ones keep their daily numbers. The line under the
   counter, shown once a read worked, says when and "{diff} since the count at {since}": the counter less the daily
   file's total (counted at its generatedAt).

   Loading: the page never waits for one source. The copy of downloads.json kept in localStorage
   (CACHE_KEY) from the last visit fills it at once; downloads.json (through site.js's TapirData, from
   jsDelivr's copy when GitHub's raw files are slow) and the first live read start together, and the
   first to arrive fills the page: GitHub's count alone fills everything but the chart, with the line
   "Live from GitHub, read at {time}", until a daily file arrives (useLive, useDaily). #download-loading
   says the numbers are being read until then, and that they could not be read when the file failed
   and nothing else has arrived. When a part of the data does not look right, that part stays hidden: a
   number that can't be read is left out, not shown wrong. Every text shown is in the page's HTML
   (the data-* templates of #stats-section and #files-section among them), and assets/site.js
   translates it (assets/i18n/<language>/downloads.js), so this starts once the page is translated
   (TapirI18n.ready) and then reads the page's language and those texts. */
(function () {
    'use strict';

    var DATA_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/downloads.json';
    var RELEASE_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation/releases/tag/';
    var LIVE_URL = 'https://api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases?per_page=100';
    var LIVE_EVERY = 120000;
    var LIVE_PAGE = 100;
    var LIVE_RESERVE = 10;  // the calls left to the reader's other uses of GitHub's API
    var DRIP_MOST = 120;    // more new downloads than this in one read are shown at once, not ticked in
    var DRIP_STEP = 900;    // the least time between two ticks, longer than a digit's roll (downloads.css)
    var SECOND_READ = 30000; // the second live read comes this soon after the first, the rest LIVE_EVERY apart
    var CACHE_KEY = 'tapir-downloads-v1'; // the last downloads.json read, in localStorage, shown at once next time
    var SEEN_KEY = 'tapir-downloads-seen-v1'; // the last live read, in localStorage: where the counter starts next time
    var BUMP_MS = 600;      // how long a count that changed stays lit (setCount)
    var MOST_UNITS = 200000; // more new downloads than this at once are shown at once, not moved in step
    var RELEASES_SHOWN = 6; // the releases By Tapir version lists before "Show all", as many as By Archicad version has rows
    // A version in a file name (TapirInstaller_Win_2.1.0.exe), written "<version>" in the kind of file,
    // as tools/generate_download_data.py writes it.
    var VERSION_IN_NAME = /_[0-9]+(\.[0-9]+)+(?=\.[A-Za-z0-9]+$)/;
    var DAY = 86400000;
    // Since 2.2.0 (7 Dec 2026) something fetches its Mac Add-On files around the clock with hardly any
    // installer downloads: 11 Mac Add-On downloads for each Mac installer, against 2.35 to 2.68 for the
    // four releases before it (2.03 on Windows). So a release published since AUTOMATED_SINCE counts its
    // Mac Add-On files at most at the usual ratio to its Mac installer downloads, the median of the
    // USUAL_FROM releases before it (USUAL_RATIO when they can't tell), each file cut in proportion, and
    // the snapshots of history the same from the last one before it (leaveOut, leaveOutHistory).
    var AUTOMATED_SINCE = Date.UTC (2026, 11, 7);
    var USUAL_FROM = 4;
    var USUAL_RATIO = 2.4;
    var SVG_NS = 'http://www.w3.org/2000/svg';
    var DATE_PATTERN = /^([0-9]{4})-([0-9]{2})-([0-9]{2})$/;
    var TIME_PATTERN = /^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}(\.[0-9]+)?Z$/;
    // The chart's drawing, in the units of its viewBox: wide on a desktop, taller on a phone, so its
    // labels stay readable when the drawing is scaled to the width of the screen.
    var WIDTH = 1000, HEIGHT = 320, LEFT = 48, RIGHT = 12, TOP = 16, BOTTOM = 28;
    var phone = window.matchMedia ? window.matchMedia ('(max-width: 640px)') : null;
    var TICKS = [0, 10, 25, 50, 100, 250, 500, 1000, 2000, 3000, 5000, 10000, 20000, 50000, 100000];
    // Numbers and dates are written the way the page's language writes them; read in start ().
    var LOCALE = 'en';

    var stats = document.getElementById ('stats-section');
    var files = document.getElementById ('files-section');
    if (!stats || !files || !window.fetch) {
        return;
    }
    var chart = document.getElementById ('download-chart');
    var readout = document.getElementById ('download-readout');
    var steps = [];        // every step of the chart, oldest first
    var shown = [];        // the steps of the time span shown
    var span = '365';      // the time span: days, or "all"
    var selected = -1;     // the index in shown of the step read out
    var scale = null;      // the chart's x and y of the last drawing
    var daily = null;      // what downloads.json says: { releases, history, end, total }
    var shownTotal = null; // the number the counter shows
    var dripTimer = 0;     // the next download the counter ticks in
    var allReleases = false; // whether By Tapir version lists every release
    var current = [];      // the releases shown: the daily file's, then GitHub's live count
    var moving = null;     // the way of every number to the newest read, in step with the counter (wayTo)
    var bumps = new WeakMap (); // the counts lit up, with the timer that puts each out
    var liveTimer = 0;     // the next live read
    var notBefore = 0;     // when the next live read is due
    var failures = 0;      // live reads that failed in a row
    var reading = false;   // a live read is waiting for GitHub
    var liveReads = 0;     // live reads that worked
    var lastLive = null;   // the last live read, merged again when a newer daily file arrives
    var ready = false;     // the sections are shown and their controls listen
    var chartReady = false; // the chart is shown and listens
    var loading = null;    // the line that says the numbers are being read, or could not be

    function format (text, values) {
        return String (text || '').replace (/\{(\w+)\}/g, function (match, key) {
            return Object.prototype.hasOwnProperty.call (values, key) ? String (values[key]) : match;
        });
    }

    function isCount (value) {
        return typeof value === 'number' && isFinite (value) && value >= 0 && Math.floor (value) === value;
    }

    function number (value, digits) {
        try {
            return value.toLocaleString (LOCALE, { maximumFractionDigits: digits || 0, minimumFractionDigits: digits || 0 });
        } catch (e) {
            return value.toFixed (digits || 0);
        }
    }

    function parseDate (text) {
        var match = DATE_PATTERN.exec (text);
        return match ? Date.UTC (+match[1], +match[2] - 1, +match[3]) : NaN;
    }

    // A date, or a time to the second in UTC.
    function parseTime (text) {
        return TIME_PATTERN.test (text) ? Date.parse (text) : parseDate (text);
    }

    function dateText (time, options) {
        options = options || { day: 'numeric', month: 'short', year: 'numeric' };
        options.timeZone = 'UTC';
        try {
            return new Date (time).toLocaleDateString (LOCALE, options);
        } catch (e) {
            return new Date (time).toISOString ().slice (0, 10);
        }
    }

    function template (element, name) {
        return element.getAttribute ('data-' + name) || '';
    }

    function svg (name, attributes) {
        var element = document.createElementNS (SVG_NS, name);
        Object.keys (attributes || {}).forEach (function (key) {
            element.setAttribute (key, attributes[key]);
        });
        return element;
    }

    // The downloads of a set of files: {win, mac, all}, or null when a count is not a whole number.
    function sums (counts) {
        if (!counts || typeof counts !== 'object') {
            return null;
        }
        var result = { win: 0, mac: 0, all: 0 };
        var good = Object.keys (counts).every (function (kind) {
            var count = counts[kind];
            if (!isCount (count)) {
                return false;
            }
            result.all += count;
            if (/_Win(_|$)/.test (kind)) {
                result.win += count;
            } else if (/_Mac(_|$)/.test (kind)) {
                result.mac += count;
            }
            return true;
        });
        return good ? result : null;
    }

    // The Mac Add-On and Mac installer downloads of a set of files.
    function macCounts (files) {
        var result = { addOn: 0, installer: 0 };
        Object.keys (files).forEach (function (kind) {
            if (/^TapirAddOn_.*_Mac$/.test (kind)) {
                result.addOn += files[kind];
            } else if (/^TapirInstaller_Mac(_|$)/.test (kind)) {
                result.installer += files[kind];
            }
        });
        return result;
    }

    // Mac Add-On downloads for each Mac installer download, as the releases before AUTOMATED_SINCE had them.
    function usualRatio (rows) {
        var ratios = rows.filter (function (row) { return row.published < AUTOMATED_SINCE; })
            .sort (function (a, b) { return a.published - b.published; }).slice (-USUAL_FROM)
            .map (function (row) { return macCounts (row.files); })
            .filter (function (mac) { return mac.installer > 0; })
            .map (function (mac) { return mac.addOn / mac.installer; })
            .sort (function (a, b) { return a - b; });
        if (!ratios.length) {
            return USUAL_RATIO;
        }
        var middle = Math.floor (ratios.length / 2);
        return ratios.length % 2 ? ratios[middle] : (ratios[middle - 1] + ratios[middle]) / 2;
    }

    // The releases since AUTOMATED_SINCE with their Mac Add-On files cut to the usual ratio, in place:
    // files and sums as counted here, raw as GitHub counts them, automated the downloads left out.
    function leaveOut (rows) {
        var ratio = usualRatio (rows);
        rows.forEach (function (row) {
            row.raw = row.files;
            row.automated = 0;
            var mac = macCounts (row.files);
            var most = Math.round (mac.installer * ratio);
            if (row.published < AUTOMATED_SINCE || mac.addOn <= most) {
                return;
            }
            // Each file in proportion, rounded down, and the downloads that leaves over to the files
            // with the largest remainders, so the files add up to most.
            var files = {}, rests = [], left = most;
            Object.keys (row.raw).forEach (function (kind) {
                if (!/^TapirAddOn_.*_Mac$/.test (kind)) {
                    files[kind] = row.raw[kind];
                    return;
                }
                var share = row.raw[kind] * most / mac.addOn;
                files[kind] = Math.floor (share);
                left -= files[kind];
                rests.push ({ kind: kind, rest: share - files[kind] });
            });
            rests.sort (function (a, b) { return b.rest - a.rest; }).slice (0, left).forEach (function (item) { files[item.kind]++; });
            row.files = files;
            row.sums = sums (files);
            row.automated = mac.addOn - most;
        });
        return ratio;
    }

    // The snapshots after the last one before AUTOMATED_SINCE, less the Mac Add-On downloads since that
    // one beyond the ratio to the Mac installer downloads since it, in place.
    function leaveOutHistory (history, ratio) {
        var base = history.filter (function (day) { return day.date <= AUTOMATED_SINCE; }).pop ();
        if (!base) {
            return;
        }
        var from = macCounts (base.files);
        history.forEach (function (day) {
            if (day.date <= base.date) {
                return;
            }
            var mac = macCounts (day.files);
            var extra = Math.max (mac.addOn - from.addOn - Math.round ((mac.installer - from.installer) * ratio), 0);
            extra = Math.min (extra, day.sums.mac);
            day.sums.mac -= extra;
            day.sums.all -= extra;
            day.total = Math.max (day.total - extra, 0);
        });
    }

    function readReleases (data) {
        var releases = (data && Array.isArray (data.releases)) ? data.releases : [];
        var rows = releases.map (function (release) {
            var published = release && parseTime (release.published);
            var total = release && sums (release.files);
            if (!release || typeof release.tag !== 'string' || isNaN (published) || !total) {
                return null;
            }
            return { tag: release.tag, published: published, files: release.files, sums: total };
        });
        if (!rows.length || rows.some (function (row) { return !row; })) {
            return null;
        }
        leaveOut (rows);
        return rows.sort (function (a, b) { return a.published - b.published; });
    }

    function readHistory (data) {
        var days = (data && Array.isArray (data.history)) ? data.history : [];
        return days.map (function (day) {
            var date = day && parseDate (day.date);
            var total = day && sums (day.files);
            return (!isNaN (date) && total && isCount (day.total)) ? { date: date, total: day.total, sums: total, files: day.files } : null;
        }).filter (Boolean).sort (function (a, b) { return a.date - b.date; });
    }

    // The chart's steps: the releases' averages up to the second snapshot, the day changes after it.
    function readSteps (releases, history, end) {
        var result = [];
        var measuredFrom = history.length >= 2 ? history[0].date : Infinity;
        releases.forEach (function (release, i) {
            var next = i + 1 < releases.length ? releases[i + 1].published : end;
            var days = Math.max ((next - release.published) / DAY, 1);
            var to = Math.min (next, measuredFrom);
            release.days = (next - release.published) / DAY;
            release.perDay = release.sums.all / days;
            if (to > release.published) {
                result.push ({ start: release.published, end: to, win: release.sums.win / days, mac: release.sums.mac / days,
                               all: release.sums.all / days, tag: release.tag, from: release.published, to: next });
            }
        });
        for (var k = 1; k < history.length; k++) {
            var before = history[k - 1], after = history[k], gap = (after.date - before.date) / DAY;
            if (gap < 1) {
                continue;
            }
            result.push ({ start: before.date, end: after.date, from: before.date, to: after.date - DAY,
                           win: Math.max (after.sums.win - before.sums.win, 0) / gap,
                           mac: Math.max (after.sums.mac - before.sums.mac, 0) / gap,
                           all: Math.max (after.sums.all - before.sums.all, 0) / gap });
        }
        return result;
    }

    function showFigure (name, value, label) {
        var cell = document.querySelector ('#download-figures [data-figure="' + name + '"]');
        if (!cell) {
            return;
        }
        setCount (cell.querySelector ('strong'), value);
        if (label !== undefined) {
            cell.querySelector ('.figure-label').textContent = label;
        }
        cell.hidden = false;
    }

    // The counter's digits: each a strip of 0-9 twice, moved up to its digit. A digit that grows past 9
    // goes on to the second 0-9 and then jumps back to the first without moving, so it rolls forward
    // like an odometer's. Any other character (a group separator) stands still. A number with another
    // shape (one more digit) is drawn anew, its digits rolling up from 0.
    function odometer (value) {
        var box = document.querySelector ('#download-counter .dl-odometer');
        var text = number (value);
        var shape = text.replace (/[0-9]/g, '0');
        if (box.getAttribute ('data-shape') !== shape) {
            box.textContent = '';
            box.setAttribute ('data-shape', shape);
            text.split ('').forEach (function (character) {
                if (!/[0-9]/.test (character)) {
                    var still = document.createElement ('span');
                    still.textContent = character;
                    box.appendChild (still);
                    return;
                }
                var digit = document.createElement ('span');
                digit.className = 'digit';
                digit.setAttribute ('data-value', '0');
                var strip = document.createElement ('span');
                strip.className = 'strip';
                for (var n = 0; n < 20; n++) {
                    var row = document.createElement ('span');
                    row.textContent = String (n % 10);
                    strip.appendChild (row);
                }
                strip.addEventListener ('transitionend', function () {
                    var at = Number (digit.getAttribute ('data-value'));
                    strip.style.transition = 'none';
                    strip.style.transform = 'translateY(' + (-at) + 'em)';
                    void strip.offsetWidth;
                    strip.style.transition = '';
                });
                digit.appendChild (strip);
                box.appendChild (digit);
            });
            void box.offsetWidth;
        }
        var digits = box.querySelectorAll ('.digit');
        text.replace (/[^0-9]/g, '').split ('').forEach (function (character, i) {
            var digit = digits[i], to = Number (character), from = Number (digit.getAttribute ('data-value'));
            if (to === from) {
                return;
            }
            digit.setAttribute ('data-value', character);
            digit.firstChild.style.transform = 'translateY(' + (-(to < from ? to + 10 : to)) + 'em)';
        });
        document.getElementById ('download-count-text').textContent = text;
    }

    // The counter at value, and the live line's count since the daily one with it.
    function showTotal (value) {
        shownTotal = value;
        odometer (value);
        follow (value);
        var since = document.querySelector ('#download-live strong');
        if (since && daily && !daily.live) {
            since.textContent = signed (value - daily.total);
        }
    }

    // The counter goes to target one download at a time, spread over the time until the next read, so
    // it ticks like a live count and never shows a number GitHub has not counted yet. More than
    // DRIP_MOST at once (the first read, or a read after a long pause) rolls there in one go.
    function dripTo (target) {
        clearTimeout (dripTimer);
        var gap = target - shownTotal;
        if (gap <= 0 || gap > DRIP_MOST) {
            showTotal (target);
            return;
        }
        var every = Math.max (LIVE_EVERY / gap, DRIP_STEP);
        (function tick () {
            dripTimer = setTimeout (function () {
                showTotal (shownTotal + 1);
                if (shownTotal < target) {
                    tick ();
                }
            }, every);
        }) ();
    }


    function signed (value) {
        return (value < 0 ? '−' : '+') + number (Math.abs (value));
    }

    function renderFigures (releases, history, end) {
        var total = { win: 0, mac: 0, all: 0 };
        releases.forEach (function (release) {
            total.win += release.sums.win;
            total.mac += release.sums.mac;
            total.all += release.sums.all;
        });
        // The change against the snapshot about 30 days before the latest one, when there are two.
        var latest = history[history.length - 1];
        var earlier = latest && history.filter (function (day) { return day.date >= latest.date - 30 * DAY; })[0];
        var change = document.querySelector ('#download-counter .change');
        if (change && earlier && earlier !== latest) {
            var diff = latest.total - earlier.total;
            var days = Math.round ((latest.date - earlier.date) / DAY);
            change.textContent = format (template (stats, days === 1 ? 'change-one' : 'change'), {
                sign: diff >= 0 ? '+' : '−', diff: number (Math.abs (diff)), days: number (days)
            });
        }
        var newest = releases[releases.length - 1];
        showFigure ('newest', number (newest.sums.all / Math.max ((end - newest.published) / DAY, 1)),
                    format (template (stats, 'newest'), { tag: newest.tag }));
        if (total.win + total.mac > 0) {
            showFigure ('windows', number (total.win / (total.win + total.mac) * 100) + '%');
        }
        showFigure ('releases', number (releases.length),
                    format (template (stats, 'releases'), { month: dateText (releases[0].published, { month: 'long', year: 'numeric' }) }));
    }

    // The items of a list, one per key in order: kept when the list already has those keys, so a link
    // keeps its focus and a bar slides to its new length, and made again with make (key) otherwise.
    function itemsFor (list, keys, make) {
        var items = Array.prototype.slice.call (list.children);
        var same = items.length === keys.length && items.every (function (item, i) { return item.getAttribute ('data-key') === String (keys[i]); });
        if (!same) {
            list.textContent = '';
            items = keys.map (function (key) {
                var item = make (key);
                item.setAttribute ('data-key', key);
                list.appendChild (item);
                return item;
            });
        }
        return items;
    }

    // A count's new text; one that changed lights up for BUMP_MS, so the numbers that moved are seen.
    function setCount (element, text) {
        if (element.textContent === text) {
            return;
        }
        if (element.textContent) {
            element.classList.add ('dl-bump');
            clearTimeout (bumps.get (element));
            bumps.set (element, setTimeout (function () { element.classList.remove ('dl-bump'); }, BUMP_MS));
        }
        element.textContent = text;
    }

    function releaseLink (tag) {
        var link = document.createElement ('a');
        link.href = RELEASE_URL + encodeURIComponent (tag);
        link.textContent = tag;
        return link;
    }

    // A row of By Archicad version or By Tapir version: its label, the Windows and Mac bars, the count.
    function barItem (label) {
        var item = document.createElement ('li');
        var name = document.createElement ('span');
        name.className = 'label';
        name.appendChild (label);
        var bars = document.createElement ('span');
        bars.className = 'bars';
        bars.setAttribute ('aria-hidden', 'true');
        ['win', 'mac'].forEach (function (system) {
            var bar = document.createElement ('i');
            bar.className = system;
            bars.appendChild (bar);
        });
        var count = document.createElement ('span');
        count.className = 'count';
        item.appendChild (name);
        item.appendChild (bars);
        item.appendChild (count);
        return item;
    }

    function showBars (item, counts, most) {
        item.querySelector ('.win').style.width = (counts.win / most * 100) + '%';
        item.querySelector ('.mac').style.width = (counts.mac / most * 100) + '%';
        var count = item.querySelector ('.count');
        setCount (count, number (counts.win + counts.mac));
        count.title = 'Windows ' + number (counts.win) + ' · Mac ' + number (counts.mac);
    }

    function renderTable (releases) {
        var rows = releases.slice ().reverse ();
        var items = itemsFor (document.querySelector ('#release-table tbody'), rows.map (function (release) { return release.tag; }), function (tag) {
            var row = document.createElement ('tr');
            var name = document.createElement ('td');
            name.appendChild (releaseLink (tag));
            row.appendChild (name);
            for (var i = 0; i < 4; i++) {
                row.appendChild (document.createElement ('td'));
            }
            return row;
        });
        rows.forEach (function (release, i) {
            var cells = items[i].children;
            cells[1].textContent = dateText (release.published);
            setCount (cells[2], number (release.sums.all));
            cells[3].textContent = number (release.days, 1);
            // A release replaced on its first day has no day of its own to average over.
            setCount (cells[4], release.days >= 1 ? number (release.perDay) : '–');
        });
    }

    // By file: the kinds the page explains, each with its share of the largest as a bar.
    function renderKinds (releases) {
        var groups = { addon: 0, installer: 0, office: 0, versioned: 0, other: 0 };
        releases.forEach (function (release) {
            Object.keys (release.files).forEach (function (kind) {
                var group = /^TapirAddOn_/.test (kind) ? 'addon'
                    : /^TapirInstaller_(Win|Mac)$/.test (kind) ? 'installer'
                    : /^TapirInstaller_(Win|Mac)_office$/.test (kind) ? 'office'
                    : /^TapirInstaller_.*_<version>$/.test (kind) ? 'versioned' : 'other';
                groups[group] += release.files[kind];
            });
        });
        var most = Math.max.apply (null, Object.keys (groups).map (function (key) { return groups[key]; }));
        Object.keys (groups).forEach (function (key) {
            var row = document.querySelector ('#download-kinds [data-group="' + key + '"]');
            if (!row) {
                return;
            }
            setCount (row.querySelector ('.dl-count'), number (groups[key]));
            row.querySelector ('.dl-bar i').style.width = (most ? Math.max (groups[key] / most * 100, 0.5) : 0) + '%';
            row.hidden = (key === 'other' || key === 'office') && groups[key] === 0;
        });
    }

    // By Archicad version: the Add-On files' downloads per version, Windows and Mac, newest first.
    function renderVersions (releases) {
        var versions = {};
        releases.forEach (function (release) {
            Object.keys (release.files).forEach (function (kind) {
                var match = /^TapirAddOn_AC([0-9]+)_(Win|Mac)$/.exec (kind);
                if (match) {
                    var counts = versions[match[1]] = versions[match[1]] || { win: 0, mac: 0 };
                    counts[match[2] === 'Win' ? 'win' : 'mac'] += release.files[kind];
                }
            });
        });
        var keys = Object.keys (versions).sort (function (a, b) { return b - a; });
        var most = Math.max.apply (null, keys.map (function (key) { return versions[key].win + versions[key].mac; }).concat ([1]));
        var items = itemsFor (document.getElementById ('download-versions'), keys, function (key) {
            return barItem (document.createTextNode (format (template (files, 'version'), { version: key })));
        });
        keys.forEach (function (key, i) { showBars (items[i], versions[key], most); });
        document.getElementById ('versions-card').hidden = keys.length === 0;
        showLegend ();
    }

    // By Tapir version: every release's downloads of its Windows and Mac files (as By Archicad version;
    // the first releases' Grasshopper file is left out), the newest first; the newest
    // RELEASES_SHOWN until the button shows them all.
    function renderReleaseBars (releases) {
        var button = document.getElementById ('releases-more');
        var rows = releases.slice ().reverse ();
        var most = Math.max.apply (null, rows.map (function (release) { return release.sums.win + release.sums.mac; }).concat ([1]));
        var items = itemsFor (document.getElementById ('download-releases'), rows.map (function (release) { return release.tag; }), function (tag) {
            return barItem (releaseLink (tag));
        });
        rows.forEach (function (release, i) {
            items[i].hidden = !allReleases && i >= RELEASES_SHOWN;
            showBars (items[i], release.sums, most);
        });
        button.hidden = rows.length <= RELEASES_SHOWN;
        button.setAttribute ('aria-expanded', allReleases ? 'true' : 'false');
        button.textContent = format (template (files, allReleases ? 'releases-newest' : 'releases-all'),
                                     { count: number (allReleases ? RELEASES_SHOWN : rows.length) });
        document.getElementById ('releases-card').hidden = rows.length === 0;
        showLegend ();
    }

    // The Windows and Mac legend above the two cards, only while one of them is shown.
    function showLegend () {
        var legend = files.querySelector ('.dl-legend');
        if (legend) {
            legend.hidden = document.getElementById ('versions-card').hidden && document.getElementById ('releases-card').hidden;
        }
    }

    function sqrtScale (top) {
        var height = HEIGHT - TOP - BOTTOM;
        return function (value) {
            return TOP + height - Math.sqrt (Math.max (value, 0) / top) * height;
        };
    }

    // The steps of the chosen time span, cut at its start.
    function stepsShown () {
        if (!steps.length) {
            return [];
        }
        var end = steps[steps.length - 1].end;
        var start = span === 'all' ? steps[0].start : Math.max (steps[0].start, end - Number (span) * DAY);
        return steps.filter (function (step) { return step.end > start; }).map (function (step) {
            var copy = Object.assign ({}, step);
            copy.start = Math.max (step.start, start);
            return copy;
        });
    }

    function drawChart () {
        WIDTH = phone && phone.matches ? 420 : 1000;
        HEIGHT = phone && phone.matches ? 300 : 320;
        shown = stepsShown ();
        chart.textContent = '';
        scale = null;
        if (!shown.length) {
            return;
        }
        var first = shown[0].start, last = shown[shown.length - 1].end;
        var x = function (time) {
            return LEFT + (time - first) / Math.max (last - first, DAY) * (WIDTH - LEFT - RIGHT);
        };
        var highest = Math.max.apply (null, shown.map (function (step) { return step.win + step.mac; }));
        var top = TICKS.filter (function (tick) { return tick >= highest; })[0] || highest;
        var y = sqrtScale (top || 1);
        scale = { x: x, y: y, first: first, last: last };

        var drawing = svg ('svg', { viewBox: '0 0 ' + WIDTH + ' ' + HEIGHT, width: WIDTH, height: HEIGHT, 'aria-hidden': 'true', focusable: 'false' });
        // The scale: the ticks that leave at least 16 units between them, from the top down.
        var placed = [];
        TICKS.filter (function (tick) { return tick <= top; }).reverse ().forEach (function (tick) {
            var at = y (tick);
            if (placed.some (function (other) { return Math.abs (other - at) < 16; })) {
                return;
            }
            placed.push (at);
            drawing.appendChild (svg ('line', { class: tick ? 'grid' : 'axis', x1: LEFT, x2: WIDTH - RIGHT, y1: at, y2: at }));
            var label = svg ('text', { x: LEFT - 8, y: at + 4, 'text-anchor': 'end' });
            label.textContent = number (tick);
            drawing.appendChild (label);
        });
        // The months, or the years for a span of more than two years.
        var date = new Date (first), years = (last - first) / DAY > 760;
        var month = Date.UTC (date.getUTCFullYear (), date.getUTCMonth () + 1, 1);
        var every = (last - first) / DAY > (WIDTH < 600 ? 100 : 200) ? (WIDTH < 600 ? 3 : 2) : 1;
        for (; month < last; month = Date.UTC (new Date (month).getUTCFullYear (), new Date (month).getUTCMonth () + every, 1)) {
            var m = new Date (month).getUTCMonth ();
            if (years && m !== 0) {
                continue;
            }
            var text = svg ('text', { x: x (month), y: HEIGHT - 8, 'text-anchor': 'middle' });
            text.textContent = years ? String (new Date (month).getUTCFullYear ())
                : dateText (month, m === 0 ? { month: 'short', year: 'numeric' } : { month: 'short' });
            drawing.appendChild (text);
        }
        // Windows from the axis, Mac on top of it: one outline of steps each.
        [['win', function () { return 0; }, function (s) { return s.win; }],
         ['mac', function (s) { return s.win; }, function (s) { return s.win + s.mac; }]].forEach (function (layer) {
            var path = '';
            shown.forEach (function (step, i) {
                var at = y (layer[2] (step)).toFixed (1);
                path += (i ? 'L' : 'M') + x (step.start).toFixed (1) + ' ' + at + 'L' + x (step.end).toFixed (1) + ' ' + at;
            });
            for (var i = shown.length - 1; i >= 0; i--) {
                var at = y (layer[1] (shown[i])).toFixed (1);
                path += 'L' + x (shown[i].end).toFixed (1) + ' ' + at + 'L' + x (shown[i].start).toFixed (1) + ' ' + at;
            }
            drawing.appendChild (svg ('path', { class: 'layer-' + layer[0], d: path + 'Z' }));
        });
        drawing.appendChild (svg ('g', { class: 'readout' }));
        chart.appendChild (drawing);
        var tip = document.createElement ('div');
        tip.className = 'dl-tip';
        tip.hidden = true;
        chart.appendChild (tip);
        chart.setAttribute ('aria-label', format (template (stats, 'chart-label'), { first: dateText (first), last: dateText (last - DAY) }));
        if (selected < 0 || selected >= shown.length) {
            selected = shown.length - 1;
        }
        showReadout (selected, false);
    }

    function tipRow (name, value, swatch, total) {
        var row = document.createElement ('div');
        row.className = 'tip-row' + (total ? ' tip-total' : '');
        var label = document.createElement ('span');
        label.className = 'tip-name';
        if (swatch) {
            var mark = document.createElement ('i');
            mark.className = 'swatch ' + swatch;
            label.appendChild (mark);
        }
        label.appendChild (document.createTextNode (name));
        var amount = document.createElement ('span');
        amount.className = 'tip-value';
        amount.textContent = number (value);
        row.appendChild (label);
        row.appendChild (amount);
        return row;
    }

    function stepLabel (step) {
        var from = dateText (step.from), to = dateText (Math.max (step.to, step.from));
        if (step.tag) {
            return format (template (stats, 'tip-release'), { tag: step.tag, from: from, to: dateText (step.to) });
        }
        return from === to ? from : format (template (stats, 'tip-days'), { from: from, to: to });
    }

    function showReadout (index, announce) {
        var group = chart.querySelector ('.readout');
        var tip = chart.querySelector ('.dl-tip');
        if (!group || !tip || !scale) {
            return;
        }
        group.textContent = '';
        if (index < 0) {
            tip.hidden = true;
            return;
        }
        selected = index;
        var step = shown[index];
        var middle = scale.x ((step.start + step.end) / 2);
        group.appendChild (svg ('line', { class: 'guide', x1: middle, x2: middle, y1: TOP, y2: HEIGHT - BOTTOM }));
        group.appendChild (svg ('circle', { class: 'focus-dot focus-win', cx: middle, cy: scale.y (step.win), r: 4 }));
        group.appendChild (svg ('circle', { class: 'focus-dot focus-mac', cx: middle, cy: scale.y (step.win + step.mac), r: 4 }));
        var labels = document.querySelectorAll ('.dl-legend li');
        var names = [labels[0] ? labels[0].textContent.trim () : 'Windows', labels[1] ? labels[1].textContent.trim () : 'Mac'];
        var label = stepLabel (step);
        tip.textContent = '';
        var head = document.createElement ('strong');
        head.textContent = label;
        tip.appendChild (head);
        tip.appendChild (tipRow (names[0], step.win, 'win'));
        tip.appendChild (tipRow (names[1], step.mac, 'mac'));
        tip.appendChild (tipRow (template (stats, 'total-label'), step.all, '', true));
        var left = middle / WIDTH * 100;
        tip.style.left = left < 50 ? 'calc(' + left + '% + 12px)' : '';
        tip.style.right = left < 50 ? '' : 'calc(' + (100 - left) + '% + 12px)';
        tip.hidden = false;
        if (announce) {
            readout.textContent = label + ': ' + names[0] + ' ' + number (step.win) + ', ' + names[1] + ' ' + number (step.mac)
                + ', ' + template (stats, 'total-label') + ' ' + number (step.all);
        }
    }

    function listen () {
        chart.addEventListener ('pointermove', function (event) {
            if (!scale) {
                return;
            }
            var box = chart.getBoundingClientRect ();
            var time = scale.first + ((event.clientX - box.left) / box.width * WIDTH - LEFT) / (WIDTH - LEFT - RIGHT) * (scale.last - scale.first);
            for (var i = 0; i < shown.length; i++) {
                if (time < shown[i].end || i === shown.length - 1) {
                    showReadout (i, false);
                    return;
                }
            }
        });
        chart.addEventListener ('keydown', function (event) {
            var next = { ArrowLeft: selected - 1, ArrowRight: selected + 1, Home: 0, End: shown.length - 1 }[event.key];
            if (event.key === 'Escape') {
                showReadout (-1, false);
                return;
            }
            if (next === undefined) {
                return;
            }
            event.preventDefault ();
            showReadout (Math.min (Math.max (next, 0), shown.length - 1), true);
        });
        document.addEventListener ('pointerdown', function (event) {
            if (!chart.contains (event.target)) {
                showReadout (-1, false);
            }
        });
        Array.prototype.forEach.call (document.querySelectorAll ('.dl-ranges .chip'), function (chip, i, chips) {
            chip.addEventListener ('click', function () {
                span = chip.getAttribute ('data-range');
                Array.prototype.forEach.call (chips, function (other) {
                    other.setAttribute ('aria-pressed', other === chip ? 'true' : 'false');
                });
                selected = -1;
                drawChart ();
            });
        });
    }

    function total (releases) {
        return releases.reduce (function (sum, release) { return sum + release.sums.all; }, 0);
    }

    // The line under the counter that says how many Mac Add-On downloads leaveOut left out.
    function showLeftOut (releases) {
        var line = document.getElementById ('download-left-out');
        var count = releases.reduce (function (sum, release) { return sum + (release.automated || 0); }, 0);
        if (!line) {
            return;
        }
        line.textContent = format (template (stats, 'left-out'), { count: number (count) });
        line.hidden = count === 0;
    }

    // The numbers of a set of releases: the figures, the table and the downloads per file and version.
    function renderNumbers (releases, end) {
        releases.forEach (function (release, i) {
            var next = i + 1 < releases.length ? releases[i + 1].published : end;
            release.days = (next - release.published) / DAY;
            release.perDay = release.sums.all / Math.max (release.days, 1);
        });
        renderFigures (releases, daily.history, end);
        showLeftOut (moving ? moving.to : releases);
        renderTable (releases);
        renderKinds (releases);
        renderVersions (releases);
        renderReleaseBars (releases);
    }

    // Shows the sections and starts their controls, once there is a basis to show.
    function setUp () {
        if (ready) {
            return;
        }
        ready = true;
        document.getElementById ('download-counter').hidden = false;
        stats.hidden = false;
        files.hidden = false;
        if (loading) {
            loading.hidden = true;
        }
        document.getElementById ('releases-more').addEventListener ('click', function () {
            allReleases = !allReleases;
            renderReleaseBars (current);
        });
    }

    function showChart () {
        if (!steps.length) {
            return;
        }
        document.getElementById ('chart-card').hidden = false;
        drawChart ();
        if (!chartReady) {
            chartReady = true;
            listen ();
            if (phone && phone.addEventListener) {
                phone.addEventListener ('change', drawChart);
            }
        }
    }

    // A downloads.json (from the network, or the copy kept from the last visit) as the basis, unless
    // the basis is already a daily file at least as new. Returns whether it was used.
    function useDaily (data) {
        var releases = readReleases (data);
        var end = Date.parse (data && data.generatedAt);
        if (!releases || isNaN (end) || (daily && !daily.live && daily.end >= end)) {
            return false;
        }
        var history = readHistory (data);
        leaveOutHistory (history, usualRatio (releases));
        daily = { releases: releases, history: history, end: end, total: total (releases), live: false };
        steps = readSteps (releases, history, end);
        setUp ();
        showChart ();
        // A live read older than the daily file (remembered from a visit before it) is behind it.
        if (lastLive && lastLive.seen && lastLive.at < end) {
            lastLive = null;
            document.getElementById ('download-live').hidden = true;
        }
        if (lastLive) {
            showLive (merge (lastLive));
        } else {
            moving = null;
            current = releases;
            renderNumbers (releases, end);
            showTotal (daily.total);
        }
        return true;
    }

    // Until a daily file arrives, GitHub's own count is the basis: everything but the chart, and the
    // live line without "since"; only when the read holds every release (fewer than LIVE_PAGE), as a
    // part of them would show too small a total.
    function useLive (live, atOnce) {
        // Only the remembered read: a fresh one is newer whatever this computer's clock says.
        if (atOnce && daily && !daily.live && live.at < daily.end) {
            return;
        }
        lastLive = live;
        if (!daily && !live.complete) {
            return;
        }
        if (!daily) {
            var releases = live.rows.slice ().sort (function (a, b) { return a.published - b.published; });
            daily = { releases: releases, history: [], end: Date.now (), total: total (releases), live: true };
            setUp ();
            showTotal (daily.total);
        }
        showLive (merge (live), atOnce);
    }

    // The live read remembered from the last visit, or null when it is missing or does not look right.
    function readSeen () {
        try {
            var seen = JSON.parse (window.localStorage.getItem (SEEN_KEY) || 'null');
            var rows = seen && Array.isArray (seen.rows) && seen.rows.map (function (row) {
                var sum = row && typeof row.tag === 'string' && isCount (row.published) && sums (row.files);
                return sum ? { tag: row.tag, published: row.published, files: row.files, sums: sum } : null;
            });
            if (!rows || !rows.length || rows.some (function (row) { return !row; }) || !isCount (seen.at) || seen.at > Date.now ()) {
                return null;
            }
            leaveOut (rows);
            return { rows: rows, complete: seen.complete === true, at: seen.at, seen: true };
        } catch (e) {
            return null;
        }
    }

    function writeSeen (live) {
        try {
            window.localStorage.setItem (SEEN_KEY, JSON.stringify ({
                at: live.at, complete: live.complete,
                rows: live.rows.map (function (row) { return { tag: row.tag, published: row.published, files: row.raw || row.files }; })
            }));
        } catch (e) {}
    }

    function readCache () {
        try {
            return JSON.parse (window.localStorage.getItem (CACHE_KEY) || 'null');
        } catch (e) {
            return null;
        }
    }

    function writeCache (data) {
        try {
            window.localStorage.setItem (CACHE_KEY, JSON.stringify (data));
        } catch (e) {}
    }

    // The kind of a file, as tools/generate_download_data.py's file_kind names it.
    function fileKind (name) {
        return name.replace (VERSION_IN_NAME, '_<version>').replace (/\.[^.]*$/, '');
    }

    // GitHub's answer as the daily file's releases, or null when a part of it does not look right.
    function readLive (answer) {
        if (!Array.isArray (answer)) {
            return null;
        }
        var rows = [];
        var good = answer.every (function (release) {
            if (!release || release.draft || release.prerelease) { // a pre-release is a beta build of main
                return !!release;
            }
            var published = parseTime (release.published_at || '');
            if (typeof release.tag_name !== 'string' || isNaN (published) || !Array.isArray (release.assets)) {
                return false;
            }
            var counts = {};
            var assets = release.assets.every (function (asset) {
                if (!asset || typeof asset.name !== 'string' || !isCount (asset.download_count)) {
                    return false;
                }
                var kind = fileKind (asset.name);
                counts[kind] = (counts[kind] || 0) + asset.download_count;
                return true;
            });
            var sum = assets && sums (counts);
            rows.push ({ tag: release.tag_name, published: published, files: counts, sums: sum });
            return !!sum;
        });
        if (good) {
            leaveOut (rows);
        }
        return good ? { rows: rows, complete: answer.length < LIVE_PAGE, at: Date.now () } : null;
    }

    // The daily releases with GitHub's numbers for those it read. A release it did not read stays
    // as the daily file has it when it is older than all that were read (the 100 read are the newest),
    // and is left out otherwise (deleted since), as is any when every release was read.
    function merge (live) {
        var byTag = {};
        live.rows.forEach (function (row) { byTag[row.tag] = row; });
        var oldest = Math.min.apply (null, live.rows.map (function (row) { return row.published; }).concat ([Infinity]));
        var kept = daily.releases.filter (function (release) {
            return !byTag[release.tag] && !live.complete && release.published < oldest;
        });
        return kept.concat (live.rows).sort (function (a, b) { return a.published - b.published; });
    }

    function timeText (time) {
        var options = { hour: 'numeric', minute: '2-digit' };
        if (new Date (time).toDateString () !== new Date ().toDateString ()) {
            options.day = 'numeric';
            options.month = 'short';
        }
        try {
            return new Date (time).toLocaleString (LOCALE, options);
        } catch (e) {
            return new Date (time).toISOString ().slice (11, 16) + ' UTC';
        }
    }

    // GitHub's count shown: moved to in step with the counter, or at once (the read remembered from the
    // last visit, which is where the counter starts).
    function showLive (releases, atOnce) {
        moving = atOnce ? null : wayTo (current, releases, Date.now ());
        if (!moving) {
            current = releases;
            renderNumbers (releases, Date.now ());
        }
        // The line: its text around {diff}, which showTotal keeps in step with the counter.
        var line = document.getElementById ('download-live');
        var text = line.querySelector ('.live-text');
        var parts = format (template (stats, daily.live ? 'read-live-only' : 'read-live'), { time: timeText (lastLive.at), since: timeText (daily.end) }).split ('{diff}');
        var diff = text.querySelector ('strong') || document.createElement ('strong');
        text.textContent = parts[0];
        text.appendChild (diff);
        text.appendChild (document.createTextNode (parts.slice (1).join ('')));
        diff.textContent = signed (shownTotal - daily.total);
        diff.hidden = daily.live;
        line.hidden = false;
        if (atOnce) {
            clearTimeout (dripTimer);
            showTotal (total (releases));
        } else {
            dripTo (total (releases));
        }
    }

    // The way from the releases shown to newer ones, for follow: every new download is a unit, in an
    // order that spreads each file's new downloads evenly along the counter's way, so the numbers of
    // every release, version and file reach theirs together with the counter, each within one download
    // of its share and never going back. Null (the newer ones shown at once) when there is nothing to
    // move, a number would fall, or a release shown went away.
    function wayTo (from, to, end) {
        var before = {};
        from.forEach (function (release) { before[release.tag] = release; });
        var units = [];
        var fell = false;
        var start = to.map (function (release, r) {
            var old = before[release.tag];
            var counts = {};
            if (old) {
                delete before[release.tag];
                fell = fell || Object.keys (old.files).some (function (kind) { return !(kind in release.files); });
            }
            Object.keys (release.files).forEach (function (kind) {
                counts[kind] = old && old.files[kind] || 0;
                var gain = release.files[kind] - counts[kind];
                fell = fell || gain < 0;
                for (var j = 0; j < gain && units.length <= MOST_UNITS; j++) {
                    units.push ({ at: (j + 0.5) / gain, order: units.length, release: r, kind: kind });
                }
            });
            return counts;
        });
        if (!from.length || fell || Object.keys (before).length || !units.length || units.length > MOST_UNITS) {
            return null;
        }
        units.sort (function (a, b) { return a.at - b.at || a.order - b.order; });
        return { to: to, end: end, counts: start, units: units, done: 0, from: shownTotal, target: total (to) };
    }

    // The releases at the counter's value: the share of the new downloads the counter has shown so far
    // (all of them when the counter is already there), each release and file at its share of it.
    function follow (value) {
        if (!moving) {
            return;
        }
        var way = moving.target - moving.from;
        var units = moving.units;
        var done = way > 0 ? Math.round (units.length * Math.min (Math.max ((value - moving.from) / way, 0), 1)) : units.length;
        if (done >= units.length) {
            current = moving.to;
            renderNumbers (current, moving.end);
            moving = null;
            return;
        }
        for (; moving.done < done; moving.done++) {
            moving.counts[units[moving.done].release][units[moving.done].kind]++;
        }
        current = moving.to.map (function (release, r) {
            var counts = {};
            Object.keys (moving.counts[r]).forEach (function (kind) { counts[kind] = moving.counts[r][kind]; });
            return { tag: release.tag, published: release.published, files: counts, sums: sums (counts) };
        });
        renderNumbers (current, moving.end);
    }

    // Reads GitHub's count, then plans the next read: LIVE_EVERY later, after GitHub's limit resets
    // when few calls are left or the read was refused, and later after each failure in a row.
    function readLiveNow () {
        liveTimer = 0;
        if (document.hidden || reading) {
            return;
        }
        reading = true;
        var wait = LIVE_EVERY;
        fetch (LIVE_URL, { cache: 'no-cache', headers: { Accept: 'application/vnd.github+json' } }).then (function (response) {
            var left = parseInt (response.headers.get ('X-RateLimit-Remaining'), 10);
            var reset = parseInt (response.headers.get ('X-RateLimit-Reset'), 10) * 1000;
            if ((!response.ok || left < LIVE_RESERVE) && reset > Date.now ()) {
                wait = Math.max (wait, reset - Date.now () + 5000);
            }
            if (!response.ok) {
                throw new Error (String (response.status));
            }
            return response.json ();
        }).then (function (answer) {
            var live = readLive (answer);
            if (!live || !live.rows.length) {
                throw new Error ('not read');
            }
            failures = 0;
            liveReads++;
            if (liveReads === 1) {
                wait = Math.max (wait - LIVE_EVERY + SECOND_READ, SECOND_READ);
            }
            useLive (live);
            writeSeen (live);
        }).catch (function () {
            failures++;
            wait = Math.max (wait, LIVE_EVERY * Math.pow (2, Math.min (failures, 4)));
        }).then (function () {
            reading = false;
            plan (wait);
        });
    }

    function plan (wait) {
        clearTimeout (liveTimer);
        notBefore = Date.now () + wait;
        liveTimer = setTimeout (readLiveNow, wait);
    }

    // Live reads only while the page is in view: a hidden tab reads nothing, and once it is shown again
    // it reads when the next read is due, at once when that time has passed.
    function watch () {
        readLiveNow ();
        document.addEventListener ('visibilitychange', function () {
            clearTimeout (liveTimer);
            liveTimer = 0;
            // A read still waiting for GitHub plans the next one when it ends.
            if (!document.hidden && !reading) {
                plan (Math.max (notBefore - Date.now (), 0));
            }
        });
    }

    // downloads.json through site.js's reader, which turns to jsDelivr's copy when GitHub is slow.
    function readDaily () {
        if (window.TapirData) {
            return window.TapirData.read (DATA_URL, 'json');
        }
        return fetch (DATA_URL, { cache: 'no-cache' }).then (function (response) {
            if (!response.ok) {
                throw new Error (String (response.status));
            }
            return response.json ();
        });
    }

    // The copy of downloads.json kept from the last visit is shown at once; downloads.json and GitHub's
    // live count are read at the same time, and whichever arrives first fills the page. Only when
    // neither the file nor a copy can be read and GitHub has not answered does the line say so.
    function start () {
        LOCALE = document.documentElement.lang || 'en';
        loading = document.getElementById ('download-loading');
        if (loading) {
            loading.hidden = false;
        }
        var cached = readCache ();
        if (cached) {
            useDaily (cached);
        }
        var seen = readSeen ();
        if (seen) {
            useLive (seen, true);
        }
        readDaily ().then (function (data) {
            if (useDaily (data) || (daily && !daily.live && data && Date.parse (data.generatedAt) === daily.end)) {
                writeCache (data);
                return;
            }
            throw new Error ('not read');
        }).catch (function () {
            if (!daily && loading) {
                loading.textContent = loading.getAttribute ('data-failed');
            }
        });
        watch ();
    }

    // The labels and the language are read from the page, so it starts once it is translated.
    if (window.TapirI18n && typeof window.TapirI18n.ready === 'function') {
        window.TapirI18n.ready (start);
    } else {
        start ();
    }
}) ();
