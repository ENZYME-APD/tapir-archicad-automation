/* The Downloads page (/downloads/): the figures, the chart of downloads a day, the releases table,
   and the downloads per kind of file and per Archicad version. It reads downloads.json from the
   site-data branch on raw.githubusercontent.com (never GitHub's API), written daily by
   tools/generate_download_data.py (.github/workflows/site_data.yml):
       {"version": 1, "generatedAt": "2026-12-05T03:17:00Z",
        "releases": [{"tag": "2.1.0", "published": "2026-12-03T07:35:00Z",
                      "files": {"TapirAddOn_AC29_Win": 812, "TapirInstaller_Win": 774, ...}}, ...],
        "history": [{"date": "2026-12-05", "total": 105230, "files": {...}}, ...]}
   releases are oldest first, each with when it was published (a date alone in an older file) and
   its downloads per kind of file (the file name without its
   extension, a version in it written "<version>"); history holds the sums of all releases, one
   snapshot a day. A kind with "_Win" in it counts for Windows, "_Mac" for the Mac.

   GitHub keeps only a running total per file, so the chart has two kinds of steps. Before the
   second snapshot of history, each release is one step from the day it was published to the day
   the next one was (the newest: to generatedAt), at its downloads divided by those days, at least
   one: the average of the release that was newest then. Between two snapshots, the step is the
   change of the sums over the days between them (a sum that fell counts as 0). The read-out snaps
   to a step: the pointer or a finger, the Left/Right arrow keys, Home and End; Esc, or a tap or click
   elsewhere, hides it, and it rests on the latest step when the page opens.

   When the file cannot be read, or a part of it does not look right, that part stays hidden: a
   number that can't be read is left out, not shown wrong. Every text shown is in the page's HTML
   (the data-* templates of #stats-section and #files-section among them), and assets/site.js
   translates it (assets/i18n/<language>/downloads.js), so this starts once the page is translated
   (TapirI18n.ready) and then reads the page's language and those texts. */
(function () {
    'use strict';

    var DATA_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/downloads.json';
    var RELEASE_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation/releases/tag/';
    var DAY = 86400000;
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
        return rows.sort (function (a, b) { return a.published - b.published; });
    }

    function readHistory (data) {
        var days = (data && Array.isArray (data.history)) ? data.history : [];
        return days.map (function (day) {
            var date = day && parseDate (day.date);
            var total = day && sums (day.files);
            return (!isNaN (date) && total && isCount (day.total)) ? { date: date, total: day.total, sums: total } : null;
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
        cell.querySelector ('strong').textContent = value;
        if (label !== undefined) {
            cell.querySelector ('.figure-label').textContent = label;
        }
        cell.hidden = false;
    }

    function renderFigures (releases, history, end) {
        var total = { win: 0, mac: 0, all: 0 };
        releases.forEach (function (release) {
            total.win += release.sums.win;
            total.mac += release.sums.mac;
            total.all += release.sums.all;
        });
        showFigure ('total', number (total.all));
        // The change against the snapshot about 30 days before the latest one, when there are two.
        var latest = history[history.length - 1];
        var earlier = latest && history.filter (function (day) { return day.date >= latest.date - 30 * DAY; })[0];
        var change = document.querySelector ('#download-figures .change');
        if (change && earlier && earlier !== latest) {
            var diff = latest.total - earlier.total;
            change.textContent = format (template (stats, 'change'), {
                sign: diff >= 0 ? '+' : '−', diff: number (Math.abs (diff)), days: number ((latest.date - earlier.date) / DAY)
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

    function renderTable (releases, end) {
        var body = document.querySelector ('#release-table tbody');
        body.textContent = '';
        releases.slice ().reverse ().forEach (function (release) {
            var row = document.createElement ('tr');
            var name = document.createElement ('td');
            var link = document.createElement ('a');
            link.href = RELEASE_URL + encodeURIComponent (release.tag);
            link.textContent = release.tag;
            name.appendChild (link);
            row.appendChild (name);
            // A release replaced on its first day has no day of its own to average over.
            [dateText (release.published), number (release.sums.all), number (release.days, 1),
             release.days >= 1 ? number (release.perDay) : '–'].forEach (function (text) {
                var cell = document.createElement ('td');
                cell.textContent = text;
                row.appendChild (cell);
            });
            body.appendChild (row);
        });
    }

    // By file: the four kinds the page explains, each with its share of the largest as a bar.
    function renderKinds (releases) {
        var groups = { addon: 0, installer: 0, versioned: 0, other: 0 };
        releases.forEach (function (release) {
            Object.keys (release.files).forEach (function (kind) {
                var group = /^TapirAddOn_/.test (kind) ? 'addon'
                    : /^TapirInstaller_(Win|Mac)$/.test (kind) ? 'installer'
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
            row.querySelector ('.bar-value').textContent = number (groups[key]);
            row.querySelector ('.bar-track i').style.width = (most ? Math.max (groups[key] / most * 100, 0.5) : 0) + '%';
            row.hidden = key === 'other' && groups[key] === 0;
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
        var list = document.getElementById ('download-versions');
        list.textContent = '';
        keys.forEach (function (key) {
            var counts = versions[key];
            var item = document.createElement ('li');
            var label = document.createElement ('span');
            label.className = 'label';
            label.textContent = format (template (files, 'version'), { version: key });
            var bars = document.createElement ('span');
            bars.className = 'bars';
            bars.setAttribute ('aria-hidden', 'true');
            ['win', 'mac'].forEach (function (system) {
                var bar = document.createElement ('i');
                bar.className = system;
                bar.style.width = (counts[system] / most * 100) + '%';
                bars.appendChild (bar);
            });
            var count = document.createElement ('span');
            count.className = 'count';
            count.textContent = number (counts.win + counts.mac);
            count.title = 'Windows ' + number (counts.win) + ' · Mac ' + number (counts.mac);
            item.appendChild (label);
            item.appendChild (bars);
            item.appendChild (count);
            list.appendChild (item);
        });
        document.getElementById ('versions-card').hidden = keys.length === 0;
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
        tip.className = 'chart-tip';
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
        var tip = chart.querySelector ('.chart-tip');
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
        var labels = document.querySelectorAll ('.chart-legend li');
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

    function render (data) {
        var releases = readReleases (data);
        var end = Date.parse (data && data.generatedAt);
        if (!releases || isNaN (end)) {
            return;
        }
        var history = readHistory (data);
        steps = readSteps (releases, history, end);
        renderFigures (releases, history, end);
        renderTable (releases, end);
        stats.hidden = false;
        if (steps.length) {
            document.getElementById ('chart-card').hidden = false;
            drawChart ();
            listen ();
            if (phone && phone.addEventListener) {
                phone.addEventListener ('change', drawChart);
            }
        }
        renderKinds (releases);
        renderVersions (releases);
        files.hidden = false;
    }

    function start () {
        LOCALE = document.documentElement.lang || 'en';
        fetch (DATA_URL, { cache: 'no-cache' }).then (function (response) {
            if (!response.ok) {
                throw new Error (String (response.status));
            }
            return response.json ();
        }).then (render).catch (function () {
            stats.hidden = true;
            files.hidden = true;
        });
    }

    // The labels and the language are read from the page, so it starts once it is translated.
    if (window.TapirI18n && typeof window.TapirI18n.ready === 'function') {
        window.TapirI18n.ready (start);
    } else {
        start ();
    }
}) ();
