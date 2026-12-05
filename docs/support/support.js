/* The Support page (/support/): the give buttons, and the money in and out.

   The give buttons. The addresses are in the page's HTML, on #give-links: data-once (a coffee, once)
   and data-monthly (every month). For each one that is set, the [data-give] button of that kind gets
   the address and is shown, and its [data-give-fallback] button (an e-mail to the project) is hidden.
   One that is empty or still the placeholder (ADD-DONATION-LINK-HERE) leaves the e-mail button,
   so a card never links to nowhere. Only https addresses are used.

   The money in and out (#funds-section). It reads funds.json from the site-data branch on
   raw.githubusercontent.com, written daily by tools/generate_funds_data.py from the Open Collective
   ledger (.github/workflows/site_data.yml); its docstring has the format. Amounts are whole cents.
   With ?sample in the address it reads the made-up funds-sample.json next to this file instead; a
   file with "sample": true shows the note #funds-sample above its figures. When the file cannot be
   read, or does not look right, the section stays hidden: a figure that can't be read is left out,
   not shown wrong. Every text shown is in the page's HTML (the data-* templates of #funds-section
   among them), translated by assets/site.js (assets/i18n/<language>/support.js), so this starts
   once the page is translated (TapirI18n.ready). Category names go through TapirI18n.t. The card,
   chart, tooltip, bars and table are site.css's (.data-card, .chart, .chart-tip, .bar-list,
   .schedule); dates are written as WEBSITE_STYLE.md section 9 says, "5 December 2026" in English. */
(function () {
    'use strict';

    var DATA_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/funds.json';
    var SAMPLE_URL = 'funds-sample.json';
    var SVG_NS = 'http://www.w3.org/2000/svg';
    var MONTH_PATTERN = /^([0-9]{4})-([0-9]{2})$/;
    var DATE_PATTERN = /^([0-9]{4})-([0-9]{2})-([0-9]{2})$/;
    // The chart's drawing, in the units of its viewBox: wide on a desktop, taller on a phone, so its
    // labels stay readable when the drawing is scaled to the width of the screen.
    var WIDTH = 1000, HEIGHT = 300, LEFT = 56, RIGHT = 8, TOP = 16, BOTTOM = 28;
    var MONTHS_SHOWN = 12;
    var EXPENSES_SHOWN = 6;
    var phone = window.matchMedia ? window.matchMedia ('(max-width: 640px)') : null;
    var LOCALE = 'en-GB';  // read in start (), once the page is translated; English dates as "5 December 2026"
    var CURRENCY = 'EUR';

    var section = document.getElementById ('funds-section');
    var chart = document.getElementById ('funds-chart');
    var readout = document.getElementById ('funds-readout');
    var months = [];       // the months shown, oldest first: {time, in, out}
    var selected = -1;     // the index in months of the month read out
    var scale = null;      // the chart's slot width and y of the last drawing

    // The give buttons.
    function showGiveLinks () {
        var give = document.getElementById ('give-links');
        if (!give) {
            return;
        }
        ['once', 'monthly'].forEach (function (kind) {
            var url = (give.getAttribute ('data-' + kind) || '').trim ();
            if (!/^https:\/\/\S+$/.test (url)) {
                return;
            }
            var link = give.querySelector ('[data-give="' + kind + '"]');
            var fallback = give.querySelector ('[data-give-fallback="' + kind + '"]');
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

    function format (text, values) {
        return String (text || '').replace (/\{(\w+)\}/g, function (match, key) {
            return Object.prototype.hasOwnProperty.call (values, key) ? String (values[key]) : match;
        });
    }

    function translate (text) {
        return window.TapirI18n && typeof window.TapirI18n.t === 'function' ? window.TapirI18n.t (text) : text;
    }

    function isCents (value) {
        return typeof value === 'number' && isFinite (value) && Math.floor (value) === value;
    }

    // An amount in cents, as money in the page's language: "€1,234", or "€12.50" with cents when
    // asked (the expenses).
    function money (cents, withCents) {
        var digits = withCents && cents % 100 ? 2 : 0;
        try {
            return (cents / 100).toLocaleString (LOCALE, { style: 'currency', currency: CURRENCY, minimumFractionDigits: digits, maximumFractionDigits: digits });
        } catch (e) {
            return CURRENCY + ' ' + (cents / 100).toFixed (digits);
        }
    }

    function number (value) {
        try {
            return value.toLocaleString (LOCALE);
        } catch (e) {
            return String (value);
        }
    }

    function dateText (time, options) {
        options.timeZone = 'UTC';
        try {
            return new Date (time).toLocaleDateString (LOCALE, options);
        } catch (e) {
            return new Date (time).toISOString ().slice (0, 10);
        }
    }

    function monthText (time, short) {
        return dateText (time, short ? { month: 'short' } : { month: 'long', year: 'numeric' });
    }

    function svg (name, attributes) {
        var element = document.createElementNS (SVG_NS, name);
        Object.keys (attributes || {}).forEach (function (key) {
            element.setAttribute (key, attributes[key]);
        });
        return element;
    }

    function element (name, className, text) {
        var made = document.createElement (name);
        if (className) {
            made.className = className;
        }
        if (text !== undefined) {
            made.textContent = text;
        }
        return made;
    }

    function safeUrl (url) {
        return typeof url === 'string' && /^https:\/\/opencollective\.com\/\S+$/.test (url) ? url : '';
    }

    // The data, checked: null when a part the section needs does not look right.
    function read (data) {
        if (!data || data.version !== 1 || typeof data.currency !== 'string' || !/^[A-Z]{3}$/.test (data.currency)) {
            return null;
        }
        var totals = data.totals || {};
        if (!isCents (totals.in) || !isCents (totals.out) || !isCents (totals.balance) || !Array.isArray (data.months)) {
            return null;
        }
        var rows = data.months.map (function (row) {
            var match = MONTH_PATTERN.exec (row && row.month);
            if (!match || !isCents (row.in) || !isCents (row.out)) {
                return null;
            }
            return { time: Date.UTC (+match[1], +match[2] - 1, 1), in: row.in, out: row.out };
        });
        if (!rows.length || rows.some (function (row) { return !row; })) {
            return null;
        }
        return { data: data, months: rows.sort (function (a, b) { return a.time - b.time; }) };
    }

    function showFigure (name, text) {
        var cell = section.querySelector ('[data-figure="' + name + '"]');
        if (!cell) {
            return;
        }
        if (text === null) {
            cell.hidden = true;
            return;
        }
        cell.querySelector ('strong').textContent = text;
    }

    function renderFigures (data, shown) {
        var sum = function (key) { return shown.reduce (function (total, row) { return total + row[key]; }, 0); };
        showFigure ('in', money (sum ('in')));
        showFigure ('out', money (sum ('out')));
        showFigure ('balance', money (data.totals.balance));
        var count = data.supporters && data.supporters.count;
        showFigure ('supporters', typeof count === 'number' && count >= 0 ? number (count) : null);
    }

    function renderTable (shown) {
        var body = document.querySelector ('#funds-table tbody');
        var heads = Array.prototype.map.call (document.querySelectorAll ('#funds-table th'), function (head) {
            return head.textContent.trim ();
        });
        body.textContent = '';
        shown.slice ().reverse ().forEach (function (row) {
            var line = document.createElement ('tr');
            [monthText (row.time), money (row.in), money (row.out), money (row.in - row.out)].forEach (function (text, i) {
                var cell = element ('td', i ? '' : 'cell-wide', text);
                if (i) {
                    cell.setAttribute ('data-label', heads[i] || '');
                }
                line.appendChild (cell);
            });
            body.appendChild (line);
        });
    }

    function renderCategories (data) {
        var list = document.getElementById ('funds-categories');
        var rows = (Array.isArray (data.categories) ? data.categories : []).filter (function (row) {
            return row && typeof row.name === 'string' && isCents (row.out) && row.out > 0;
        });
        var most = Math.max.apply (null, rows.map (function (row) { return row.out; }).concat ([1]));
        rows.forEach (function (row) {
            var item = element ('li');
            var line = element ('div', 'bar-row');
            line.appendChild (element ('span', 'bar-name', translate (row.name)));
            line.appendChild (element ('span', 'bar-value', money (row.out)));
            var bar = element ('div', 'bar-track');
            bar.setAttribute ('aria-hidden', 'true');
            var fill = element ('i');
            fill.style.width = Math.max (1, row.out / most * 100) + '%';
            bar.appendChild (fill);
            item.appendChild (line);
            item.appendChild (bar);
            list.appendChild (item);
        });
        list.closest ('.data-card').hidden = !rows.length;
    }

    function renderExpenses (data) {
        var list = document.getElementById ('funds-expenses');
        var rows = (Array.isArray (data.expenses) ? data.expenses : []).filter (function (row) {
            return row && DATE_PATTERN.test (row.date) && isCents (row.amount) && typeof row.description === 'string';
        }).slice (0, EXPENSES_SHOWN);
        rows.forEach (function (row) {
            var item = element ('li');
            var url = safeUrl (row.url);
            var what = element (url ? 'a' : 'span', 'fd-what', row.description || translate (row.category || 'Other'));
            if (url) {
                what.href = url;
            }
            var match = DATE_PATTERN.exec (row.date);
            item.appendChild (what);
            item.appendChild (element ('span', 'bar-value', money (row.amount, true)));
            item.appendChild (element ('span', 'fd-meta', dateText (Date.UTC (+match[1], +match[2] - 1, +match[3]), { day: 'numeric', month: 'long', year: 'numeric' })
                + ' · ' + translate (row.category || 'Other')));
            list.appendChild (item);
        });
        list.closest ('.data-card').hidden = !rows.length;
    }

    function renderNames (data) {
        var supporters = data.supporters || {};
        var named = (Array.isArray (supporters.named) ? supporters.named : []).filter (function (row) {
            return row && typeof row.name === 'string' && row.name.trim ();
        });
        var list = document.getElementById ('funds-names');
        named.forEach (function (row) {
            list.appendChild (element ('li', '', row.name));
        });
        var others = typeof supporters.count === 'number' ? supporters.count - named.length : 0;
        if (others > 0) {
            list.appendChild (element ('li', 'fd-others', format (section.getAttribute ('data-others'), { count: number (others) })));
        }
        document.getElementById ('funds-thanks').hidden = !named.length && others <= 0;
    }

    // A round step for the y axis: 1, 2 or 5 times a power of ten, giving 3 to 5 lines.
    function niceStep (top) {
        var raw = Math.max (top, 1) / 4;
        var power = Math.pow (10, Math.floor (Math.log (raw) / Math.LN10));
        var steps = [1, 2, 5, 10].map (function (factor) { return factor * power; });
        return steps.filter (function (step) { return step >= raw; })[0];
    }

    function drawChart () {
        WIDTH = phone && phone.matches ? 420 : 1000;
        HEIGHT = 300;
        var height = HEIGHT;
        var top = Math.max.apply (null, months.map (function (row) { return Math.max (row.in, row.out); }).concat ([100]));
        var step = niceStep (top);
        var ceiling = Math.ceil (top / step) * step;
        var plot = height - TOP - BOTTOM;
        var slot = (WIDTH - LEFT - RIGHT) / months.length;
        var y = function (cents) { return TOP + plot - cents / ceiling * plot; };
        scale = { slot: slot, y: y, height: height };
        var drawing = svg ('svg', { viewBox: '0 0 ' + WIDTH + ' ' + height, width: WIDTH, height: height, 'aria-hidden': 'true', focusable: 'false' });
        drawing.appendChild (svg ('g', { class: 'band-layer' }));
        for (var tick = 0; tick <= ceiling; tick += step) {
            drawing.appendChild (svg ('line', { class: tick ? 'grid' : 'axis', x1: LEFT, x2: WIDTH - RIGHT, y1: y (tick), y2: y (tick) }));
            var label = svg ('text', { x: LEFT - 8, y: y (tick) + 4, 'text-anchor': 'end' });
            label.textContent = money (tick);
            drawing.appendChild (label);
        }
        // Two bars a month, side by side with a 2 px gap, rounded at the top only (4 px), square on
        // the baseline.
        var bar = Math.min (28, (slot - (phone && phone.matches ? 6 : 12)) / 2);
        months.forEach (function (row, i) {
            var middle = LEFT + slot * (i + .5);
            [['in', middle - bar - 1], ['out', middle + 1]].forEach (function (pair) {
                var value = row[pair[0]];
                if (value <= 0) {
                    return;
                }
                var h = Math.max (1, y (0) - y (value));
                var r = Math.min (4, h, bar / 2);
                var x0 = pair[1], x1 = pair[1] + bar, base = y (0), top = base - h;
                drawing.appendChild (svg ('path', { class: 'bar-' + pair[0], d: 'M' + x0 + ' ' + base + 'V' + (top + r) + 'Q' + x0 + ' ' + top + ' ' + (x0 + r) + ' ' + top
                    + 'H' + (x1 - r) + 'Q' + x1 + ' ' + top + ' ' + x1 + ' ' + (top + r) + 'V' + base + 'Z' }));
            });
            var every = phone && phone.matches ? 2 : 1;
            if ((months.length - 1 - i) % every === 0) {
                var name = svg ('text', { x: middle, y: height - 8, 'text-anchor': 'middle' });
                var date = new Date (row.time);
                name.textContent = date.getUTCMonth () === 0 || i === 0 ? dateText (row.time, { month: 'short', year: '2-digit' }) : monthText (row.time, true);
                drawing.appendChild (name);
            }
        });
        chart.textContent = '';
        chart.appendChild (drawing);
        var tip = element ('div', 'chart-tip');
        tip.hidden = true;
        chart.appendChild (tip);
        if (selected >= 0) {
            showReadout (selected, false);
        }
    }

    function tipRow (name, value, swatch, total) {
        var row = element ('div', 'tip-row' + (total ? ' tip-total' : ''));
        var label = element ('span', 'tip-name');
        if (swatch) {
            label.appendChild (element ('i', 'swatch ' + swatch));
        }
        label.appendChild (document.createTextNode (name));
        row.appendChild (label);
        row.appendChild (element ('span', 'tip-value', money (value)));
        return row;
    }

    function legendNames () {
        var labels = section.querySelectorAll ('.chart-legend li');
        return [labels[0] ? labels[0].textContent.trim () : 'Received', labels[1] ? labels[1].textContent.trim () : 'Spent'];
    }

    function showReadout (index, announce) {
        var tip = chart.querySelector ('.chart-tip');
        var layer = chart.querySelector ('.band-layer');
        if (!tip || !layer || !scale) {
            return;
        }
        layer.textContent = '';
        if (index < 0) {
            selected = -1;
            tip.hidden = true;
            return;
        }
        selected = index;
        var row = months[index];
        layer.appendChild (svg ('rect', { class: 'band', x: LEFT + scale.slot * index, y: TOP, width: scale.slot, height: scale.height - TOP - BOTTOM }));
        var names = legendNames ();
        var net = section.getAttribute ('data-net-label') || 'Left over';
        tip.textContent = '';
        tip.appendChild (element ('strong', '', monthText (row.time)));
        tip.appendChild (tipRow (names[0], row.in, 'in'));
        tip.appendChild (tipRow (names[1], row.out, 'out'));
        tip.appendChild (tipRow (net, row.in - row.out, '', true));
        var left = (LEFT + scale.slot * (index + .5)) / WIDTH * 100;
        tip.style.left = left < 50 ? 'calc(' + left + '% + 24px)' : '';
        tip.style.right = left < 50 ? '' : 'calc(' + (100 - left) + '% + 24px)';
        tip.hidden = false;
        if (announce) {
            readout.textContent = monthText (row.time) + ': ' + names[0] + ' ' + money (row.in) + ', ' + names[1] + ' ' + money (row.out)
                + ', ' + net + ' ' + money (row.in - row.out);
        }
    }

    function listen () {
        chart.addEventListener ('pointermove', function (event) {
            if (!scale) {
                return;
            }
            var box = chart.getBoundingClientRect ();
            var at = ((event.clientX - box.left) / box.width * WIDTH - LEFT) / scale.slot;
            showReadout (Math.min (Math.max (Math.floor (at), 0), months.length - 1), false);
        });
        chart.addEventListener ('pointerleave', function (event) {
            if (event.pointerType === 'mouse') {
                showReadout (-1, false);
            }
        });
        chart.addEventListener ('keydown', function (event) {
            var next = { ArrowLeft: selected - 1, ArrowRight: selected + 1, Home: 0, End: months.length - 1 }[event.key];
            if (event.key === 'Escape') {
                showReadout (-1, false);
                return;
            }
            if (next === undefined) {
                return;
            }
            event.preventDefault ();
            showReadout (Math.min (Math.max (selected < 0 && event.key === 'ArrowLeft' ? months.length - 1 : next, 0), months.length - 1), true);
        });
        document.addEventListener ('pointerdown', function (event) {
            if (!chart.contains (event.target)) {
                showReadout (-1, false);
            }
        });
    }

    function render (data, isSample) {
        var checked = read (data);
        if (!checked) {
            return;
        }
        data = checked.data;
        CURRENCY = data.currency;
        months = checked.months.slice (-MONTHS_SHOWN);
        renderFigures (data, months);
        renderTable (months);
        renderCategories (data);
        renderExpenses (data);
        renderNames (data);
        var sample = isSample || data.sample === true;
        document.getElementById ('funds-sample').hidden = !sample;
        document.getElementById ('funds-figures').classList.toggle ('gap-top', sample);
        var source = safeUrl (data.source && data.source.url);
        if (source) {
            document.querySelector ('#funds-source a').href = source;
            document.getElementById ('funds-source').hidden = false;
        }
        chart.setAttribute ('aria-label', chart.getAttribute ('aria-label') + ' ' + format (section.getAttribute ('data-chart-label'),
            { first: monthText (months[0].time), last: monthText (months[months.length - 1].time) }));
        section.hidden = false;
        drawChart ();
        listen ();
        if (phone && phone.addEventListener) {
            phone.addEventListener ('change', drawChart);
        }
    }

    function start () {
        showGiveLinks ();
        if (!section || !chart || !window.fetch) {
            return;
        }
        var lang = document.documentElement.lang || 'en';
        LOCALE = lang === 'en' ? 'en-GB' : lang;
        var isSample = /[?&]sample(=|&|$)/.test (location.search);
        fetch (isSample ? SAMPLE_URL : DATA_URL, { cache: 'no-cache' }).then (function (response) {
            if (!response.ok) {
                throw new Error (String (response.status));
            }
            return response.json ();
        }).then (function (data) {
            render (data, isSample);
        }).catch (function () {
            section.hidden = true;
        });
    }

    // The labels and the language are read from the page, so it starts once it is translated.
    if (window.TapirI18n && typeof window.TapirI18n.ready === 'function') {
        window.TapirI18n.ready (start);
    } else if (document.readyState === 'loading') {
        document.addEventListener ('DOMContentLoaded', start);
    } else {
        start ();
    }
}) ();
