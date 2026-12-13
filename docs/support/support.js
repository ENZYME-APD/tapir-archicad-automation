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
    // The two charts, received and spent: small multiples in the accent's green on one scale, so no
    // second colour is needed. Each is drawn at the width it has on the page (redrawn when that
    // changes), in px, so its 11 px labels stay 11 px.
    var HEIGHT = 220, LEFT = 56, RIGHT = 8, TOP = 12, BOTTOM = 28;
    var MONTHS_SHOWN = 12;
    var EXPENSES_SHOWN = 6;
    var LOCALE = 'en-GB';  // read in start (), once the page is translated; English dates as "5 December 2026"
    var CURRENCY = 'EUR';

    var section = document.getElementById ('funds-section');
    var charts = [document.getElementById ('funds-chart-in'), document.getElementById ('funds-chart-out')];
    var readout = document.getElementById ('funds-readout');
    var months = [];       // the months shown, oldest first: {time, in, out}
    var selected = -1;     // the index in months of the month read out, on both charts
    var active = null;     // the chart whose tooltip shows it: the one pointed at or focused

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

    // The scale both charts share: the larger of the two series sets it.
    function ceilingOf () {
        var top = Math.max.apply (null, months.map (function (row) { return Math.max (row.in, row.out); }).concat ([100]));
        var step = niceStep (top);
        return { step: step, ceiling: Math.ceil (top / step) * step };
    }

    function geometry (chart) {
        var width = Math.max (280, Math.round (chart.clientWidth || 480));
        var plot = HEIGHT - TOP - BOTTOM;
        var scale = ceilingOf ();
        return {
            width: width, slot: (width - LEFT - RIGHT) / months.length, step: scale.step, ceiling: scale.ceiling,
            y: function (cents) { return TOP + plot - cents / scale.ceiling * plot; }
        };
    }

    // One chart: a bar a month, rounded at the top (4 px), square on the baseline.
    function drawChart (chart) {
        var key = chart.getAttribute ('data-series');
        var g = geometry (chart);
        chart.geometry = g;
        var drawing = svg ('svg', { viewBox: '0 0 ' + g.width + ' ' + HEIGHT, width: g.width, height: HEIGHT, 'aria-hidden': 'true', focusable: 'false' });
        drawing.appendChild (svg ('g', { class: 'band-layer' }));
        for (var tick = 0; tick <= g.ceiling; tick += g.step) {
            drawing.appendChild (svg ('line', { class: tick ? 'grid' : 'axis', x1: LEFT, x2: g.width - RIGHT, y1: g.y (tick), y2: g.y (tick) }));
            var label = svg ('text', { x: LEFT - 8, y: g.y (tick) + 4, 'text-anchor': 'end' });
            label.textContent = money (tick);
            drawing.appendChild (label);
        }
        var bar = Math.max (2, Math.min (24, g.slot - 6));
        var every = g.slot < 36 ? 2 : 1;
        months.forEach (function (row, i) {
            var middle = LEFT + g.slot * (i + .5);
            var value = row[key];
            if (value > 0) {
                var h = Math.max (1, g.y (0) - g.y (value));
                var r = Math.min (4, h, bar / 2);
                var x0 = middle - bar / 2, x1 = middle + bar / 2, base = g.y (0), top = base - h;
                drawing.appendChild (svg ('path', { class: 'bar', d: 'M' + x0 + ' ' + base + 'V' + (top + r) + 'Q' + x0 + ' ' + top + ' ' + (x0 + r) + ' ' + top
                    + 'H' + (x1 - r) + 'Q' + x1 + ' ' + top + ' ' + x1 + ' ' + (top + r) + 'V' + base + 'Z' }));
            }
            if ((months.length - 1 - i) % every === 0) {
                var name = svg ('text', { x: middle, y: HEIGHT - 8, 'text-anchor': 'middle' });
                name.textContent = new Date (row.time).getUTCMonth () === 0 || i === 0
                    ? dateText (row.time, { month: 'short', year: '2-digit' }) : monthText (row.time, true);
                drawing.appendChild (name);
            }
        });
        chart.textContent = '';
        chart.appendChild (drawing);
        var tip = element ('div', 'chart-tip');
        tip.hidden = true;
        chart.appendChild (tip);
    }

    function drawCharts () {
        charts.forEach (drawChart);
        showReadout (selected, false);
    }

    function tipRow (name, value, total) {
        var row = element ('div', 'tip-row' + (total ? ' tip-total' : ''));
        row.appendChild (element ('span', 'tip-name', name));
        row.appendChild (element ('span', 'tip-value', money (value)));
        return row;
    }

    // The names of the columns of the table: the month, received, spent, left over (translated).
    function columnNames () {
        var heads = document.querySelectorAll ('#funds-table th');
        return ['Month', 'Received', 'Spent', 'Left over'].map (function (fallback, i) {
            return heads[i] ? heads[i].textContent.trim () : fallback;
        });
    }

    // The month at index, shaded on both charts, its numbers in the tooltip of the active chart.
    function showReadout (index, announce) {
        selected = index;
        charts.forEach (function (chart) {
            var layer = chart.querySelector ('.band-layer');
            var tip = chart.querySelector ('.chart-tip');
            var g = chart.geometry;
            if (!layer || !tip || !g) {
                return;
            }
            layer.textContent = '';
            tip.hidden = true;
            if (index < 0) {
                return;
            }
            layer.appendChild (svg ('rect', { class: 'band', x: LEFT + g.slot * index, y: TOP, width: g.slot, height: HEIGHT - TOP - BOTTOM }));
            if (chart !== active) {
                return;
            }
            var row = months[index];
            var names = columnNames ();
            tip.textContent = '';
            tip.appendChild (element ('strong', '', monthText (row.time)));
            tip.appendChild (tipRow (names[1], row.in));
            tip.appendChild (tipRow (names[2], row.out));
            tip.appendChild (tipRow (names[3], row.in - row.out, true));
            var left = (LEFT + g.slot * (index + .5)) / g.width * 100;
            tip.style.left = left < 50 ? 'calc(' + left + '% + 16px)' : '';
            tip.style.right = left < 50 ? '' : 'calc(' + (100 - left) + '% + 16px)';
            tip.hidden = false;
        });
        if (announce && index >= 0) {
            var row = months[index];
            var names = columnNames ();
            readout.textContent = monthText (row.time) + ': ' + names[1] + ' ' + money (row.in) + ', ' + names[2] + ' ' + money (row.out)
                + ', ' + names[3] + ' ' + money (row.in - row.out);
        }
    }

    function listen () {
        charts.forEach (function (chart) {
            chart.addEventListener ('pointermove', function (event) {
                var g = chart.geometry;
                if (!g) {
                    return;
                }
                active = chart;
                var box = chart.getBoundingClientRect ();
                var at = ((event.clientX - box.left) / box.width * g.width - LEFT) / g.slot;
                showReadout (Math.min (Math.max (Math.floor (at), 0), months.length - 1), false);
            });
            chart.addEventListener ('pointerleave', function (event) {
                if (event.pointerType === 'mouse') {
                    showReadout (-1, false);
                }
            });
            chart.addEventListener ('focus', function () {
                active = chart;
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
                active = chart;
                showReadout (Math.min (Math.max (selected < 0 && event.key === 'ArrowLeft' ? months.length - 1 : next, 0), months.length - 1), true);
            });
        });
        document.addEventListener ('pointerdown', function (event) {
            if (!charts.some (function (chart) { return chart.contains (event.target); })) {
                showReadout (-1, false);
            }
        });
        // Redrawn at the width the charts have, when the window or the text size changes it.
        var widths = charts.map (function (chart) { return chart.clientWidth; });
        var redraw = function () {
            var now = charts.map (function (chart) { return chart.clientWidth; });
            if (now.some (function (width, i) { return width !== widths[i]; })) {
                widths = now;
                drawCharts ();
            }
        };
        if (window.ResizeObserver) {
            var observer = new ResizeObserver (redraw);
            charts.forEach (function (chart) { observer.observe (chart); });
        } else {
            window.addEventListener ('resize', redraw);
        }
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
        var span = format (section.getAttribute ('data-chart-label'),
            { first: monthText (months[0].time), last: monthText (months[months.length - 1].time) });
        charts.forEach (function (chart) {
            chart.setAttribute ('aria-label', chart.getAttribute ('aria-label') + ' ' + span);
        });
        section.hidden = false;
        drawCharts ();
        listen ();
    }

    function start () {
        showGiveLinks ();
        if (!section || !charts[0] || !charts[1] || !window.fetch) {
            return;
        }
        var lang = document.documentElement.lang || 'en';
        LOCALE = lang === 'en' ? 'en-GB' : lang;
        var isSample = /[?&]sample(=|&|$)/.test (location.search);
        // The site-data file through TapirData.read (site.js), which reads jsDelivr's copy when GitHub
        // is slow; the sample is a file of the site itself.
        var read = !isSample && window.TapirData ? window.TapirData.read (DATA_URL, 'json') : fetch (isSample ? SAMPLE_URL : DATA_URL, { cache: 'no-cache' }).then (function (response) {
            if (!response.ok) {
                throw new Error (String (response.status));
            }
            return response.json ();
        });
        read.then (function (data) {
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
