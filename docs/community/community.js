/* The Community page (/community/): the Momentum figures, the top contributors and the
   growth chart. It reads community.json from the site-data branch on raw.githubusercontent.com
   (never GitHub's API), written daily by tools/generate_community_data.py
   (.github/workflows/site_data.yml). Only counts, never the text of a message:
       {"version": 1,
        "months": [{"month": "2026-10", "commits": 1861, "issuesOpened": 41, "pullRequestsMerged": 37,
                    "discordMessages": 512, "discordMembers": 637}, ...],
        "totals": {"commits": 4321, "discordMessages": 12345, "discordMembers": 678,
                   "discordMembersChange": {"diff": 23, "days": 30}, "participants": 234},
        "topContributors": [{"name": "Jane Doe", "login": "janedoe", "commits": 120, "reports": 6,
                             "tests": 3, "since": "2025-04",
                             "releases": 31,
                             "commands": {"built": {"count": 37, "areas": ["elements", ...]},
                                          "asked": {"count": 2, "areas": [...]}},
                             "components": {"built": 3, "asked": 1},
                             "scripts": ["Room Finishes Schedule", ...],
                             "highlights": ["The Script Manager installs shared scripts.", ...],
                             "parts": ["addon", "grasshopper", ...],
                             "pulls": {"count": 24, "largest": [{"number": 2968, "title": "..."}, ...]}},
                            ...]}
   Every key but "version" is optional, and so is every key inside "totals".
   months: the months follow one another without gaps, oldest first, from the first month of the
   project; the current, unfinished month is left out, or its values read as a drop. The chart
   stacks commits, issues opened plus pull requests merged, and Discord messages per month, and
   draws discordMembers (the members at the end of each month) as a line on its own scale on the
   right. A series is drawn only when every month has a whole number of at least 0 for it; the
   table under the chart lists every number. The chart reads out one month at a time: the pointer
   or a finger snaps to the nearest month, the Left/Right arrow keys move month by month, Home and
   End jump to the first and last month, and Esc, or a tap or click elsewhere, hides it. It shows a
   guide line, a dot on each drawn series and a tooltip with the month's values (a value the data
   does not have reads "–", never 0) and the total of the stack; a key or a tap also writes them to
   the aria-live region #growth-readout. It rests on the latest month when the page opens. Each
   legend entry is a toggle button (aria-pressed) that hides or shows its series, and the stack and
   its left scale are drawn again for the layers shown; the last stacked layer shown stays on.
   totals: each figure is shown only when it is a whole number of at least 0. discordMembersChange
   is the change in members between the two member counts compared, "days" apart ("+23 in 30
   days"); it is left out unless both are whole numbers and days is at least 1.
   topContributors: per person, "commits" (co-authored commits included), "reports" (issues they
   opened that a merged fix closed) and "tests" (pull requests they tested in Archicad, passed or
   failed), and "login", their GitHub login, which links the name to their GitHub profile. Every
   one of these is optional: an older file has only "name" and "commits", and then only the
   commits are shown. A count that is not a whole number of at least 0 counts as 0, and an entry
   without any count is left out. Bots are left out (Claude, claude[bot], github-actions[bot] and
   any name or login ending in [bot]), and a person listed under two names is counted once: names
   that only differ in case or accents are one person, and so are the names in ALIASES. The five
   with the most commits, reports and tests together are shown, each with the counts above 0 as
   separate numbers ("44 commits · 11 reports · 24 tests"), never their sum.
   Each name opens a profile (details/summary, so a tap or Enter opens it without this script's
   help): what their work brought, in lines a CV could carry, each only when there is one. First up to
   three lines they wrote themselves, in profiles.json next to this page ({"profiles": {"login":
   ["line", ...]}}, each person edits only their own login's lines). Then, from community.json: "since",
   the month of their first commit, and "releases", how many releases shipped a commit of theirs;
   "commands" and "components", the JSON commands and Grasshopper components there today that their
   commits added, "built" when they wrote the commit, "asked" when the issue bot wrote it for their
   issue, with the command areas ("for elements, properties and MEP", translated from the English
   words; the work of a pull request is its opener's, also when its commits name no one, as with work
   done with an assistant); "scripts", the marketplace scripts they shared; their tests and reports above;
   "assisted", the percentage of the commits they wrote that an AI assistant wrote or co-wrote (Tapir is
   largely written with them: a profile says what a person brought, not that they are a programmer);
   "pulls", how many pull requests of theirs were merged and the largest by what users get, each linked
   by its title (in English, as written); "highlights",
   the Release-highlight lines of their commits, in English like the release notes; "parts", the parts
   of the repository they wrote commits in (PARTS); and links to their GitHub profile and pull
   requests. The profile of a person listed under two names joins both.
   "role" (maintainer: the repository's owner, the organisation's members and the collaborators, who may
   merge; contributor: work of theirs is merged; member: they reported or tested) gives a small symbol after
   the name, explained by a key under the list (#contributor-roles), and "maintainerSince" (the month of the
   first pull request they merged) a line "Maintainer since ..." in the profile.
   Who can be supported on GitHub Sponsors comes from sponsors.json next to community.json
   (tools/generate_sponsors.py: {"version": 1, "people": [{"login", "name"}, ...]}): #support-people lists
   them, and their profile links to the same page. Without the file, or anyone in it, neither shows.
   When the file cannot be read, or a part of it does not look right, that part stays hidden: a
   number that can't be read is left out, not shown wrong. Every text shown is in the page's HTML
   (data-change, data-commit(s), data-report(s), data-test(s), data-chart-label, data-months and
   data-month-label and data-total-label among them), and assets/site.js translates it
   (assets/i18n/<language>/community.js), so this starts once the page is translated
   (TapirI18n.ready) and then reads the page's language and those texts. */
(function () {
    'use strict';

    var COMMUNITY_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/community.json';
    var SPONSORS_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/sponsors.json';
    var SPONSORS_PAGE = 'https://github.com/sponsors/';
    var MONTH_PATTERN = /^([0-9]{4})-(0[1-9]|1[0-2])$/;
    var SVG_NS = 'http://www.w3.org/2000/svg';
    // Numbers are written the way the page's language writes them (1,234 in English, 1 234 in French);
    // read in start (), once the translation has set <html lang>.
    var LOCALE = 'en';

    // Names one person committed under, by their key (see personKey), and the name to show.
    var ALIASES = { 'tlorantfy': 'Tibor Lorántfy' };

    var section = document.getElementById ('activity-section');
    var momentum = document.getElementById ('momentum-section');
    if (!section || !momentum || !window.fetch || !window.matchMedia) {
        return;
    }
    var table = document.getElementById ('activity-table');
    // The month names and how a month and its year are written ("{month} {year}"), read in start ().
    var monthNames = [];
    var monthLabelPattern = '{month} {year}';
    var phone = window.matchMedia ('(max-width: 640px)');
    var allMonths = null;

    function format (text, values) {
        return String (text || '').replace (/\{(\w+)\}/g, function (match, key) {
            return Object.prototype.hasOwnProperty.call (values, key) ? String (values[key]) : match;
        });
    }

    function isCount (value) {
        return typeof value === 'number' && isFinite (value) && value >= 0 && Math.floor (value) === value;
    }

    function monthName (month) {
        var parts = MONTH_PATTERN.exec (month);
        var name = monthNames[parseInt (parts[2], 10) - 1];
        return name || parts[2];
    }

    function monthNumber (month) {
        var parts = MONTH_PATTERN.exec (month);
        return parseInt (parts[1], 10) * 12 + parseInt (parts[2], 10) - 1;
    }

    function monthLabel (month) {
        return format (monthLabelPattern, { month: monthName (month), year: MONTH_PATTERN.exec (month)[1] });
    }

    // The months of the file, oldest first, or null when they don't look right.
    function readMonths (data) {
        if (!data || data.version !== 1 || !Array.isArray (data.months) || data.months.length === 0) {
            return null;
        }
        var months = [];
        for (var i = 0; i < data.months.length; i++) {
            var entry = data.months[i];
            if (!entry || typeof entry !== 'object' || typeof entry.month !== 'string' || !MONTH_PATTERN.test (entry.month)) {
                return null;
            }
            months.push (entry);
        }
        months.sort (function (a, b) { return a.month < b.month ? -1 : (a.month > b.month ? 1 : 0); });
        // Months one after another, without gaps or repeats, so every bar stands for its month.
        for (var j = 1; j < months.length; j++) {
            if (monthNumber (months[j].month) !== monthNumber (months[j - 1].month) + 1) {
                return null;
            }
        }
        return months;
    }

    function svgElement (name, attributes, text) {
        var element = document.createElementNS (SVG_NS, name);
        Object.keys (attributes).forEach (function (key) {
            element.setAttribute (key, String (attributes[key]));
        });
        if (text !== undefined) {
            element.textContent = text;
        }
        return element;
    }

    // The stacked series, bottom to top, and the line on its own scale. "github" is the sum of
    // issuesOpened and pullRequestsMerged, drawn only when both are there.
    var LAYERS = ['commits', 'github', 'discordMessages'];
    var LINE = 'discordMembers';

    function valueOf (month, key) {
        if (key === 'github') {
            return isCount (month.issuesOpened) && isCount (month.pullRequestsMerged) ? month.issuesOpened + month.pullRequestsMerged : null;
        }
        return isCount (month[key]) ? month[key] : null;
    }

    function complete (months, key) {
        return months.every (function (month) { return valueOf (month, key) !== null; });
    }

    // A round top for an axis, at least the largest value and close above it.
    function niceMax (value) {
        if (value <= 0) {
            return 1;
        }
        var power = Math.pow (10, Math.floor (Math.log10 (value)));
        var steps = [1, 1.2, 1.5, 2, 2.5, 3, 4, 5, 6, 8, 10];
        for (var i = 0; i < steps.length; i++) {
            if (steps[i] * power >= value) {
                return steps[i] * power;
            }
        }
        return 10 * power;
    }

    // The nearest value of the 1, 2, 5 series, for the ticks of the square-root scale.
    function niceRound (value) {
        if (value <= 0) {
            return 0;
        }
        var power = Math.pow (10, Math.floor (Math.log10 (value)));
        var best = power;
        [1, 2, 5, 10].forEach (function (step) {
            if (Math.abs (step * power - value) < Math.abs (best - value)) {
                best = step * power;
            }
        });
        return best;
    }

    function shortNumber (value) {
        return value >= 10000 ? Math.round (value / 1000) + 'k' : value.toLocaleString (LOCALE);
    }

    // A smooth path through the points that never overshoots them (monotone cubic, Fritsch and
    // Carlson), so a month is never drawn above or below its count. 'M' starts it, 'L' joins it on.
    function smoothPath (points, start) {
        var n = points.length;
        var d = start + points[0][0].toFixed (1) + ',' + points[0][1].toFixed (1);
        if (n < 3) {
            for (var k = 1; k < n; k++) {
                d += 'L' + points[k][0].toFixed (1) + ',' + points[k][1].toFixed (1);
            }
            return d;
        }
        var slopes = [];
        for (var i = 0; i < n - 1; i++) {
            slopes.push ((points[i + 1][1] - points[i][1]) / (points[i + 1][0] - points[i][0]));
        }
        // The tangent at each point: the harmonic mean of its two slopes (0 at a peak or a
        // trough), which keeps the curve monotone; the end points take their one slope.
        var tangents = [slopes[0]];
        for (var m = 1; m < n - 1; m++) {
            tangents.push (slopes[m - 1] * slopes[m] <= 0 ? 0 : 2 / (1 / slopes[m - 1] + 1 / slopes[m]));
        }
        tangents.push (slopes[n - 2]);
        for (var t = 0; t < n - 1; t++) {
            var dx = (points[t + 1][0] - points[t][0]) / 3;
            d += 'C' + (points[t][0] + dx).toFixed (1) + ',' + (points[t][1] + tangents[t] * dx).toFixed (1) + ' ' +
                (points[t + 1][0] - dx).toFixed (1) + ',' + (points[t + 1][1] - tangents[t + 1] * dx).toFixed (1) + ' ' +
                points[t + 1][0].toFixed (1) + ',' + points[t + 1][1].toFixed (1);
        }
        return d;
    }

    function drawGrowth (container, months, layers, withLine) {
        var small = phone.matches;
        var width = small ? 380 : 760;
        var height = small ? 280 : 360;
        var left = small ? 44 : 48;
        var right = withLine ? (small ? 36 : 48) : 12;
        var top = 16;
        var bottom = height - 34;
        var plotWidth = width - left - right;
        var count = months.length;
        var x = function (index) { return left + (count > 1 ? plotWidth * index / (count - 1) : plotWidth / 2); };

        var stacks = months.map (function (month) {
            var sum = 0;
            return layers.map (function (key) {
                var below = sum;
                sum += valueOf (month, key);
                return [below, sum];
            });
        });
        // The left scale grows by the square root: a month with a quarter of the top count is
        // drawn at half the height, so the early years stay readable next to the latest months.
        var leftMax = niceMax (Math.max.apply (null, stacks.map (function (stack) { return stack[stack.length - 1][1]; })));
        var y = function (value) { return bottom - (bottom - top) * Math.sqrt (value / leftMax); };

        var svg = svgElement ('svg', {
            viewBox: '0 0 ' + width + ' ' + height,
            role: 'img',
            'aria-label': format (section.getAttribute ('data-chart-label'), {
                first: monthLabel (months[0].month),
                last: monthLabel (months[count - 1].month)
            })
        });

        // One gradient per layer: full colour at the top, lighter towards the axis.
        var defs = svgElement ('defs', {});
        layers.forEach (function (key) {
            var gradient = svgElement ('linearGradient', { id: 'growth-fill-' + key, x1: 0, x2: 0, y1: 0, y2: 1 });
            gradient.appendChild (svgElement ('stop', { offset: '0%', 'class': 'stop stop-' + key }));
            gradient.appendChild (svgElement ('stop', { offset: '100%', 'class': 'stop stop-' + key + ' stop-low' }));
            defs.appendChild (gradient);
        });
        svg.appendChild (defs);

        // Grid and left scale: 0, then the round values at about a quarter, half and all of the height.
        var ticks = [0];
        [0.0625, 0.25, 1].forEach (function (share) {
            var value = share === 1 ? leftMax : niceRound (leftMax * share);
            if (value > ticks[ticks.length - 1]) {
                ticks.push (value);
            }
        });
        ticks.forEach (function (value) {
            var level = y (value);
            svg.appendChild (svgElement ('line', { 'class': value === 0 ? 'axis' : 'grid', x1: left, x2: width - right, y1: level.toFixed (1), y2: level.toFixed (1) }));
            svg.appendChild (svgElement ('text', { x: left - 6, y: (level + 4).toFixed (1), 'text-anchor': 'end' }, shortNumber (value)));
        });

        // The stacked areas, top layer last so its edge reads on top.
        layers.forEach (function (key, layer) {
            var upper = months.map (function (month, index) { return [x (index), y (stacks[index][layer][1])]; });
            var lower = months.map (function (month, index) { return [x (index), y (stacks[index][layer][0])]; }).reverse ();
            svg.appendChild (svgElement ('path', {
                'class': 'layer layer-' + key,
                fill: 'url(#growth-fill-' + key + ')',
                d: smoothPath (upper, 'M') + smoothPath (lower, 'L') + 'Z'
            }));
            svg.appendChild (svgElement ('path', { 'class': 'edge edge-' + key, d: smoothPath (upper, 'M') }));
        });

        // The line on its own, linear right scale.
        var lineMax = 1;
        var yLine = null;
        if (withLine) {
            lineMax = niceMax (Math.max.apply (null, months.map (function (month) { return month[LINE]; })));
            yLine = function (value) { return bottom - (bottom - top) * value / lineMax; };
            [0.5, 1].forEach (function (share) {
                svg.appendChild (svgElement ('text', { 'class': 'line-scale', x: width - right + 6, y: (yLine (lineMax * share) + 4).toFixed (1) }, shortNumber (lineMax * share)));
            });
            var points = months.map (function (month, index) { return [x (index), yLine (month[LINE])]; });
            svg.appendChild (svgElement ('path', { 'class': 'line-halo', d: smoothPath (points, 'M') }));
            svg.appendChild (svgElement ('path', { 'class': 'line', d: smoothPath (points, 'M') }));
            var lastValue = months[count - 1][LINE];
            svg.appendChild (svgElement ('circle', { 'class': 'line-dot', cx: x (count - 1).toFixed (1), cy: yLine (lastValue).toFixed (1), r: 4 }));
        }

        // A year under each January and under the first month, unless the next January's year
        // would touch it.
        var lastLabel = -Infinity;
        months.forEach (function (month, index) {
            var parts = MONTH_PATTERN.exec (month.month);
            var nextJanuary = parts[2] === '01' ? index : index + 13 - parseInt (parts[2], 10);
            if (index === 0 && nextJanuary < count && x (nextJanuary) - x (0) < 64) {
                return;
            }
            if ((index === 0 || parts[2] === '01') && x (index) - lastLabel >= 34) {
                lastLabel = x (index);
                svg.appendChild (svgElement ('line', { 'class': 'tick', x1: x (index).toFixed (1), x2: x (index).toFixed (1), y1: bottom, y2: bottom + 5 }));
                svg.appendChild (svgElement ('text', { x: x (index).toFixed (1), y: bottom + 20, 'text-anchor': index === 0 ? 'start' : 'middle' }, parts[1]));
            }
        });

        // The read-out's guide line and dots, drawn on top and moved by showReadout ().
        var readout = svgElement ('g', { 'class': 'readout', 'aria-hidden': 'true', visibility: 'hidden' });
        readout.appendChild (svgElement ('line', { 'class': 'guide', x1: 0, x2: 0, y1: top, y2: bottom }));
        layers.forEach (function (key) {
            readout.appendChild (svgElement ('circle', { 'class': 'focus-dot focus-' + key, 'data-key': key, r: 4 }));
        });
        if (withLine) {
            readout.appendChild (svgElement ('circle', { 'class': 'focus-dot focus-' + LINE, 'data-key': LINE, r: 4 }));
        }
        svg.appendChild (readout);

        container.textContent = '';
        container.appendChild (svg);
        return {
            svg: svg, readout: readout, months: months, layers: layers, withLine: withLine, stacks: stacks,
            width: width, left: left, plotWidth: plotWidth, x: x, y: y, yLine: withLine ? yLine : null
        };
    }

    function fillTable (months, keys) {
        var headRow = table.tHead.rows[0];
        Array.prototype.forEach.call (headRow.querySelectorAll ('th[data-key]'), function (th) {
            th.hidden = keys.indexOf (th.getAttribute ('data-key')) < 0;
        });
        var body = table.tBodies[0];
        body.textContent = '';
        months.slice ().reverse ().forEach (function (month) {
            var row = body.insertRow ();
            var th = document.createElement ('th');
            th.scope = 'row';
            th.textContent = monthLabel (month.month);
            row.appendChild (th);
            keys.forEach (function (key) {
                row.insertCell ().textContent = month[key].toLocaleString (LOCALE);
            });
        });
    }

    // ---- The read-out: the numbers of one month, by pointer, touch or keyboard ----

    // The series the legend hides (key: true), the month the read-out shows (its index, or null),
    // the chart drawn last (what drawGrowth returns) and the series the data has.
    var hiddenKeys = {};
    var selected = null;
    var chart = null;
    var drawable = { layers: [], withLine: false };

    // The name of a series as the page writes it: the table's heading, or the legend's for the
    // stacked issues and pull requests.
    function seriesName (key) {
        var element = key === 'github' ?
            section.querySelector ('.growth-legend [data-key="github"] button') :
            table.tHead.querySelector ('th[data-key="' + key + '"]');
        return element ? element.textContent.replace (/\s+/g, ' ').trim () : key;
    }

    function readoutValue (value) {
        return value === null ? '–' : value.toLocaleString (LOCALE);
    }

    // The rows of the read-out for one month: every series drawn, and a series the data has for
    // only some months, whose missing months read "–", never 0. Then the total of the stack drawn.
    function readoutRows (index) {
        var month = chart.months[index];
        var rows = [];
        LAYERS.concat ([LINE]).forEach (function (key) {
            var drawn = key === LINE ? chart.withLine : chart.layers.indexOf (key) >= 0;
            var partial = drawable.layers.indexOf (key) < 0 && !(key === LINE && drawable.withLine) &&
                chart.months.some (function (entry) { return valueOf (entry, key) !== null; });
            if (drawn || partial) {
                rows.push ({ key: key, name: seriesName (key), value: valueOf (month, key) });
            }
        });
        var stack = chart.stacks[index];
        rows.push ({ key: null, name: section.getAttribute ('data-total-label') || 'Total', value: stack[stack.length - 1][1] });
        return rows;
    }

    function swatch (key) {
        var element = document.createElement ('i');
        element.className = key === LINE ? 'swatch swatch-line' : 'swatch layer-' + key;
        return element;
    }

    // Shows the numbers of month index (the guide line, the dots and the tooltip); announce: also
    // writes them to the live region, for a screen reader.
    function showReadout (index, announce) {
        var count = chart.months.length;
        index = Math.max (0, Math.min (count - 1, index));
        selected = index;
        var at = chart.x (index);
        var guide = chart.readout.querySelector ('.guide');
        guide.setAttribute ('x1', at.toFixed (1));
        guide.setAttribute ('x2', at.toFixed (1));
        Array.prototype.forEach.call (chart.readout.querySelectorAll ('.focus-dot'), function (dot) {
            var key = dot.getAttribute ('data-key');
            var level = key === LINE ? chart.yLine (chart.months[index][LINE]) : chart.y (chart.stacks[index][chart.layers.indexOf (key)][1]);
            dot.setAttribute ('cx', at.toFixed (1));
            dot.setAttribute ('cy', level.toFixed (1));
        });
        chart.readout.setAttribute ('visibility', 'visible');

        var label = monthLabel (chart.months[index].month);
        var rows = readoutRows (index);
        var tip = document.getElementById ('growth-tip');
        tip.textContent = '';
        var title = document.createElement ('strong');
        title.textContent = label;
        tip.appendChild (title);
        rows.forEach (function (row) {
            var line = document.createElement ('span');
            line.className = row.key ? 'tip-row' : 'tip-row tip-total';
            var name = document.createElement ('span');
            name.className = 'tip-name';
            if (row.key) {
                name.appendChild (swatch (row.key));
            }
            name.appendChild (document.createTextNode (row.name));
            var value = document.createElement ('span');
            value.className = 'tip-value';
            value.textContent = readoutValue (row.value);
            line.appendChild (name);
            line.appendChild (value);
            tip.appendChild (line);
        });
        // Beside the guide line, never over it, and inside the chart: on its right, or on its left
        // in the right half, and at most as wide as the room on that side.
        var share = at / chart.width * 100;
        var flip = share > 50;
        var room = flip ? share : 100 - share;
        tip.style.left = flip ? 'auto' : 'calc(' + share.toFixed (2) + '% + 10px)';
        tip.style.right = flip ? 'calc(' + (100 - share).toFixed (2) + '% + 10px)' : 'auto';
        tip.style.maxWidth = 'calc(' + room.toFixed (2) + '% - 14px)';
        tip.hidden = false;

        if (announce) {
            document.getElementById ('growth-readout').textContent = label + ': ' + rows.map (function (row) {
                return row.name + ' ' + readoutValue (row.value);
            }).join ('; ');
        }
    }

    function hideReadout () {
        selected = null;
        if (chart) {
            chart.readout.setAttribute ('visibility', 'hidden');
        }
        var tip = document.getElementById ('growth-tip');
        if (tip) {
            tip.hidden = true;
        }
    }

    // The month nearest to a pointer.
    function monthAt (event) {
        var box = chart.svg.getBoundingClientRect ();
        if (!box.width) {
            return null;
        }
        var position = (event.clientX - box.left) * chart.width / box.width;
        var count = chart.months.length;
        return count > 1 ? Math.round ((position - chart.left) / chart.plotWidth * (count - 1)) : 0;
    }

    function listenToChart (frame) {
        frame.addEventListener ('pointermove', function (event) {
            if (!chart || (event.pointerType !== 'mouse' && event.buttons === 0)) {
                return;
            }
            var index = monthAt (event);
            if (index !== null && index !== selected) {
                showReadout (index, false);
            }
        });
        frame.addEventListener ('pointerdown', function (event) {
            var index = chart ? monthAt (event) : null;
            if (index !== null) {
                showReadout (index, true);
            }
        });
        frame.addEventListener ('pointerleave', function (event) {
            if (event.pointerType === 'mouse' && document.activeElement !== frame) {
                hideReadout ();
            }
        });
        frame.addEventListener ('keydown', function (event) {
            if (!chart) {
                return;
            }
            var last = chart.months.length - 1;
            var from = selected === null ? last : selected;
            var index = null;
            if (event.key === 'ArrowLeft') {
                index = selected === null ? last : from - 1;
            } else if (event.key === 'ArrowRight') {
                index = selected === null ? last : from + 1;
            } else if (event.key === 'Home') {
                index = 0;
            } else if (event.key === 'End') {
                index = last;
            } else if (event.key === 'Escape') {
                if (selected !== null) {
                    hideReadout ();
                    document.getElementById ('growth-readout').textContent = '';
                    event.preventDefault ();
                }
                return;
            } else {
                return;
            }
            event.preventDefault ();
            showReadout (index, true);
        });
        // A tap or a click anywhere else hides it.
        document.addEventListener ('pointerdown', function (event) {
            if (selected !== null && !frame.contains (event.target) && !event.target.closest ('.growth-legend')) {
                hideReadout ();
            }
        });
    }

    // A legend entry hides or shows its series; at least one stacked layer stays shown.
    function listenToLegend () {
        Array.prototype.forEach.call (section.querySelectorAll ('.growth-legend [data-key] button'), function (button) {
            button.addEventListener ('click', function () {
                var key = button.closest ('[data-key]').getAttribute ('data-key');
                if (!hiddenKeys[key] && key !== LINE) {
                    var shown = drawable.layers.filter (function (layer) { return !hiddenKeys[layer]; });
                    if (shown.length <= 1) {
                        return;
                    }
                }
                hiddenKeys[key] = !hiddenKeys[key];
                render ();
            });
        });
    }

    function render () {
        if (!allMonths) {
            return;
        }
        var months = allMonths;
        drawable = {
            layers: LAYERS.filter (function (key) { return complete (months, key); }),
            withLine: complete (months, LINE)
        };
        if (drawable.layers.length === 0) {
            section.hidden = true;
            return;
        }
        var layers = drawable.layers.filter (function (key) { return !hiddenKeys[key]; });
        var withLine = drawable.withLine && !hiddenKeys[LINE];
        var shownLayers = layers.length;
        Array.prototype.forEach.call (section.querySelectorAll ('.growth-legend [data-key]'), function (item) {
            var key = item.getAttribute ('data-key');
            item.hidden = key === LINE ? !drawable.withLine : drawable.layers.indexOf (key) < 0;
            var button = item.querySelector ('button');
            if (button) {
                button.setAttribute ('aria-pressed', hiddenKeys[key] ? 'false' : 'true');
                // The last stacked layer shown cannot be hidden.
                button.setAttribute ('aria-disabled', key !== LINE && !hiddenKeys[key] && shownLayers <= 1 ? 'true' : 'false');
            }
        });
        var frame = document.getElementById ('growth-chart');
        chart = drawGrowth (frame, months, layers, withLine);
        var tip = document.createElement ('div');
        tip.id = 'growth-tip';
        tip.className = 'growth-tip';
        tip.setAttribute ('aria-hidden', 'true');
        tip.hidden = true;
        frame.appendChild (tip);
        if (selected !== null) {
            showReadout (selected, false);
        }
        var keys = ['commits', 'issuesOpened', 'pullRequestsMerged', 'discordMessages', LINE].filter (function (key) {
            return months.every (function (month) { return isCount (month[key]); });
        });
        fillTable (months, keys);
        section.hidden = false;
    }

    // ---- Momentum ----

    function personKey (name) {
        return name.normalize ('NFD').replace (/[\u0300-\u036f]/g, '').toLowerCase ().replace (/\s+/g, ' ').trim ();
    }

    function isBot (name) {
        var key = personKey (name);
        return key === 'claude' || /\[bot\]$/.test (key);
    }

    // How many of the top contributors the page lists (community.json carries more).
    var TOP_CONTRIBUTORS = 12;
    // What a contributor is counted for, in the order they are shown.
    var CONTRIBUTIONS = ['commits', 'reports', 'tests'];
    // A GitHub login: letters, digits and single hyphens, at most 39 characters.
    var LOGIN_PATTERN = /^[A-Za-z0-9](?:[A-Za-z0-9]|-(?=[A-Za-z0-9])){0,38}$/;

    var MONTH_IN_DATA = /^([0-9]{4})-(0[1-9]|1[0-2])$/;
    // The command areas named in a line, the scripts named before "and 20 more", the release highlights
    // and the parts of the repository a profile shows; the lines a person writes themselves (profiles.json).
    var PROFILE_AREAS = 3;
    var PROFILE_SCRIPTS = 3;
    var PROFILE_HIGHLIGHTS = 2;
    var PROFILE_PARTS = 4;
    var PROFILE_PULLS = 3;
    var OWN_LINES = 3;
    // The parts of the repository a person worked on (community.json's "parts"), as chip labels; translated.
    var PARTS = {
        addon: 'Archicad Add-On', grasshopper: 'Grasshopper plugin', scripts: 'Scripts', installer: 'Installer',
        tests: 'Tests in Archicad', automation: 'Build and bots', website: 'Website'
    };
    var PROFILES_URL = 'profiles.json';
    // Where a person stands (community.json's "role"), highest first; a small symbol after the name says it.
    var ROLES = ['maintainer', 'contributor', 'member'];
    var SVG_PATHS = {
        // A shield with a check: may review and merge.
        maintainer: ['M12 3l7 3v5c0 4.5-3 8-7 9.5C8 19 5 15.5 5 11V6z', 'M9 12l2 2 4-4'],
        // A commit on its line: their work is in Tapir.
        contributor: ['M3 12h5.5', 'M15.5 12H21', 'M12 8.5a3.5 3.5 0 1 0 0 7a3.5 3.5 0 1 0 0-7z'],
        // A person: reports problems, tests changes.
        member: ['M12 4a4 4 0 1 0 0 8a4 4 0 1 0 0-8z', 'M4.5 20.5c0-3.6 3.4-6 7.5-6s7.5 2.4 7.5 6']
    };

    function strings (list) {
        return Array.isArray (list) ? list.filter (function (item) { return typeof item === 'string' && item.trim (); }) : [];
    }

    function addUnique (target, items, limit) {
        items.forEach (function (item) {
            if (target.indexOf (item) < 0 && (!limit || target.length < limit)) {
                target.push (item);
            }
        });
    }

    // Adds what one entry of community.json says a person brought to what is known of them (a person
    // listed under two names gets both).
    function addProfile (person, entry) {
        if (typeof entry.since === 'string' && MONTH_IN_DATA.test (entry.since) && (!person.since || entry.since < person.since)) {
            person.since = entry.since;
        }
        if (isCount (entry.releases)) {
            person.releases = Math.max (person.releases, entry.releases);
        }
        var commands = entry.commands && typeof entry.commands === 'object' ? entry.commands : {};
        var components = entry.components && typeof entry.components === 'object' ? entry.components : {};
        ['built', 'asked'].forEach (function (role) {
            var value = commands[role];
            if (value && typeof value === 'object' && isCount (value.count)) {
                person.commands[role].count += value.count;
                addUnique (person.commands[role].areas, strings (value.areas), PROFILE_AREAS);
            }
            if (isCount (components[role])) {
                person.components[role] += components[role];
            }
        });
        addUnique (person.scripts, strings (entry.scripts));
        addUnique (person.highlights, strings (entry.highlights), PROFILE_HIGHLIGHTS);
        addUnique (person.parts, strings (entry.parts).filter (function (part) { return PARTS.hasOwnProperty (part); }), PROFILE_PARTS);
        // A person listed under two names keeps the higher role, and the earliest month as maintainer.
        if (ROLES.indexOf (entry.role) >= 0 && (!person.role || ROLES.indexOf (entry.role) < ROLES.indexOf (person.role))) {
            person.role = entry.role;
        }
        if (typeof entry.maintainerSince === 'string' && MONTH_IN_DATA.test (entry.maintainerSince) &&
                (!person.maintainerSince || entry.maintainerSince < person.maintainerSince)) {
            person.maintainerSince = entry.maintainerSince;
        }
        if (isCount (entry.assisted) && entry.assisted <= 100) {
            person.assisted = Math.max (person.assisted || 0, entry.assisted);
        }
        var pulls = entry.pulls && typeof entry.pulls === 'object' ? entry.pulls : {};
        if (isCount (pulls.count)) {
            person.merged += pulls.count;
        }
        (Array.isArray (pulls.largest) ? pulls.largest : []).forEach (function (pull) {
            if (pull && isCount (pull.number) && typeof pull.title === 'string' && pull.title.trim () && person.largest.length < PROFILE_PULLS &&
                !person.largest.some (function (known) { return known.number === pull.number; })) {
                person.largest.push ({ number: pull.number, title: pull.title.trim () });
            }
        });
    }

    function total (person) {
        return person.commits + person.reports + person.tests;
    }

    function topContributors (list) {
        if (!Array.isArray (list)) {
            return [];
        }
        var aliasOf = {};
        Object.keys (ALIASES).forEach (function (alias) {
            aliasOf[personKey (alias)] = ALIASES[alias];
        });
        var people = {};
        list.forEach (function (entry) {
            if (!entry || typeof entry.name !== 'string' || !entry.name.trim () || isBot (entry.name)) {
                return;
            }
            if (!CONTRIBUTIONS.some (function (kind) { return isCount (entry[kind]); })) {
                return;
            }
            if (typeof entry.login === 'string' && isBot (entry.login)) {
                return;
            }
            var login = typeof entry.login === 'string' && LOGIN_PATTERN.test (entry.login) ? entry.login : null;
            var alias = aliasOf[personKey (entry.name)];
            var name = alias || entry.name.trim ();
            var key = personKey (name);
            var person = people[key] || (people[key] = {
                name: name, login: null, commits: 0, reports: 0, tests: 0, shownBy: -1, since: null, releases: 0,
                commands: { built: { count: 0, areas: [] }, asked: { count: 0, areas: [] } },
                components: { built: 0, asked: 0 }, scripts: [], highlights: [], parts: [], merged: 0, largest: [], assisted: null,
                role: null, maintainerSince: null });
            addProfile (person, entry);
            var counts = {};
            CONTRIBUTIONS.forEach (function (kind) {
                counts[kind] = isCount (entry[kind]) ? entry[kind] : 0;
                person[kind] += counts[kind];
            });
            var weight = counts.commits + counts.reports + counts.tests;
            // An alias's name wins; otherwise the spelling with the most contributions. The login
            // goes with the name shown, else it is the first one found.
            if (alias) {
                person.name = alias;
                person.shownBy = Infinity;
                person.login = person.login || login;
            } else if (weight > person.shownBy) {
                person.name = name;
                person.shownBy = weight;
                person.login = login || person.login;
            } else {
                person.login = person.login || login;
            }
        });
        return Object.keys (people).map (function (key) { return people[key]; }).filter (function (person) {
            return total (person) > 0;
        }).sort (function (a, b) {
            return total (b) - total (a) || a.name.localeCompare (b.name, LOCALE);
        }).slice (0, TOP_CONTRIBUTORS);
    }

    // "44 commits", "1 report": the page's text for one count, in the singular for 1.
    function countText (list, kind, count) {
        var attribute = count === 1 ? 'data-' + kind.replace (/s$/, '') : 'data-' + kind;
        return format (list.getAttribute (attribute) || list.getAttribute ('data-' + kind), { count: count.toLocaleString (LOCALE) });
    }

    // "July 2024" in the page's language.
    function monthText (month) {
        var match = MONTH_IN_DATA.exec (month);
        var date = new Date (Date.UTC (Number (match[1]), Number (match[2]) - 1, 15));
        try {
            return date.toLocaleDateString (LOCALE, { month: 'long', year: 'numeric', timeZone: 'UTC' });
        } catch (e) {
            return month;
        }
    }

    // The role's symbol: an svg the label beside it or the name's title explains (aria-hidden).
    function roleIcon (role) {
        var svg = document.createElementNS (SVG_NS, 'svg');
        svg.setAttribute ('viewBox', '0 0 24 24');
        svg.setAttribute ('width', '14');
        svg.setAttribute ('height', '14');
        svg.setAttribute ('aria-hidden', 'true');
        svg.setAttribute ('class', 'role-icon role-' + role);
        SVG_PATHS[role].forEach (function (d) {
            var path = document.createElementNS (SVG_NS, 'path');
            path.setAttribute ('d', d);
            svg.appendChild (path);
        });
        return svg;
    }

    function element (tag, className, text) {
        var node = document.createElement (tag);
        if (className) {
            node.className = className;
        }
        if (text !== undefined) {
            node.textContent = text;
        }
        return node;
    }

    function link (text, href) {
        var node = element ('a', '', text);
        node.href = href;
        return node;
    }

    // The page's text for a count: data-<name>-one for 1, else data-<name>-many, with {count} and the
    // other values filled in.
    function counted (list, name, count, values) {
        var text = list.getAttribute ('data-' + name + (count === 1 ? '-one' : '-many')) || list.getAttribute ('data-' + name + '-many') || '';
        values = values || {};
        values.count = count.toLocaleString (LOCALE);
        return format (text, values);
    }

    // "elements, properties and MEP" in the page's language.
    function listText (items) {
        try {
            if (window.Intl && Intl.ListFormat) {
                return new Intl.ListFormat (LOCALE, { style: 'long', type: 'conjunction' }).format (items);
            }
        } catch (e) {
            // An old browser: commas.
        }
        return items.join (', ');
    }

    function translated (text) {
        return window.TapirI18n && typeof window.TapirI18n.t === 'function' ? window.TapirI18n.t (text) : text;
    }

    // What a person's work brought, as lines a CV could carry; null when there is nothing to show.
    function profile (list, person, own, sponsored) {
        var panel = element ('div', 'profile');
        var meta = [];
        if (person.since) {
            meta.push (format (list.getAttribute ('data-since'), { month: monthText (person.since) }));
        }
        if (person.releases > 0) {
            meta.push (counted (list, 'releases', person.releases));
        }
        if (meta.length) {
            panel.appendChild (element ('p', 'profile-since', meta.join (' \u00b7 ')));
        }
        var lines = element ('ul', 'profile-lines');
        function line (text, className, lang) {
            var item = element ('li', className || '', text);
            if (lang) {
                item.lang = lang;
            }
            lines.appendChild (item);
            return item;
        }
        // Their own words first, as they wrote them.
        own.slice (0, OWN_LINES).forEach (function (text) {
            line (text, 'own', 'en');
        });
        if (person.role === 'maintainer' && person.maintainerSince) {
            line (format (list.getAttribute ('data-maintainer-since'), { month: monthText (person.maintainerSince) }));
        }
        if (person.merged > 0) {
            line (counted (list, 'merged', person.merged));
        }
        // How much of it an AI assistant wrote: Tapir is largely written with them, and a profile says so
        // rather than presenting everyone as a programmer.
        if (person.assisted !== null) {
            line (format (list.getAttribute ('data-assisted'), { percent: person.assisted.toLocaleString (LOCALE) }));
        }
        ['built', 'asked'].forEach (function (role) {
            var commands = person.commands[role];
            if (commands.count > 0) {
                var areas = commands.areas.map (translated);
                line (counted (list, role + '-commands' + (areas.length ? '' : '-plain'), commands.count, { areas: listText (areas) }));
            }
        });
        ['built', 'asked'].forEach (function (role) {
            if (person.components[role] > 0) {
                line (counted (list, role + '-components', person.components[role]));
            }
        });
        if (person.scripts.length > 0) {
            var names = person.scripts.slice (0, PROFILE_SCRIPTS);
            var more = person.scripts.length - names.length;
            if (more > 0) {
                names.push (counted (list, 'more', more));
            }
            line (counted (list, 'scripts', person.scripts.length, { names: listText (names) }));
        }
        if (person.tests > 0) {
            line (counted (list, 'tested', person.tests));
        }
        if (person.reports > 0) {
            line (counted (list, 'reported', person.reports));
        }
        person.highlights.forEach (function (text) {
            var item = line ('', 'highlight');
            var parts = (list.getAttribute ('data-highlight') || '{text}').split ('{text}');
            item.appendChild (document.createTextNode (parts[0]));
            var quote = element ('span', '', text);
            quote.lang = 'en';
            item.appendChild (quote);
            item.appendChild (document.createTextNode (parts.slice (1).join ('')));
        });
        if (lines.childNodes.length) {
            panel.appendChild (lines);
        }
        if (person.largest.length > 0) {
            var largest = element ('div', 'profile-largest');
            largest.appendChild (element ('p', 'profile-head', list.getAttribute ('data-largest')));
            var pullList = element ('ul', 'profile-lines');
            person.largest.forEach (function (pull) {
                var item = element ('li');
                var anchor = link (pull.title, 'https://github.com/ENZYME-APD/tapir-archicad-automation/pull/' + pull.number);
                anchor.lang = 'en';
                item.appendChild (anchor);
                pullList.appendChild (item);
            });
            largest.appendChild (pullList);
            panel.appendChild (largest);
        }
        if (person.parts.length > 0) {
            var work = element ('div', 'profile-work');
            work.appendChild (element ('p', 'profile-head', list.getAttribute ('data-work')));
            var chips = element ('ul', 'profile-names');
            person.parts.forEach (function (part) {
                var item = element ('li');
                item.appendChild (element ('span', 'chip', translated (PARTS[part])));
                chips.appendChild (item);
            });
            work.appendChild (chips);
            panel.appendChild (work);
        }
        if (person.login) {
            var links = element ('p', 'profile-links');
            links.appendChild (link (list.getAttribute ('data-github'), 'https://github.com/' + person.login));
            links.appendChild (link (list.getAttribute ('data-pulls'),
                'https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+author%3A' + person.login));
            if (sponsored) {
                links.appendChild (link (list.getAttribute ('data-sponsor'), SPONSORS_PAGE + person.login));
            }
            panel.appendChild (links);
        }
        return panel.childNodes.length > 0 ? panel : null;
    }

    // The people of sponsors.json that look right: [{login, name}].
    function cleanSponsors (file) {
        return (file && file.version === 1 && Array.isArray (file.people) ? file.people : []).filter (function (person) {
            return person && typeof person.login === 'string' && LOGIN_PATTERN.test (person.login) &&
                typeof person.name === 'string' && person.name.trim ();
        });
    }

    function renderSponsors (people) {
        var box = document.getElementById ('support-people');
        var list = box.querySelector ('ul');
        list.textContent = '';
        people.forEach (function (person) {
            var item = element ('li');
            item.appendChild (link (person.name.trim (), SPONSORS_PAGE + person.login));
            list.appendChild (item);
        });
        box.hidden = people.length === 0;
    }

    function renderMomentum (data, ownLines, sponsors) {
        var totals = data && data.version === 1 && data.totals && typeof data.totals === 'object' ? data.totals : {};
        var shown = 0;
        var figures = momentum.querySelectorAll ('[data-total]');
        for (var i = 0; i < figures.length; i++) {
            var key = figures[i].getAttribute ('data-total');
            var value = totals[key];
            if (!isCount (value)) {
                continue;
            }
            figures[i].querySelector ('strong').textContent = value.toLocaleString (LOCALE);
            if (key === 'discordMembers') {
                var change = totals.discordMembersChange;
                var changeElement = figures[i].querySelector ('.change');
                if (change && typeof change.diff === 'number' && Math.floor (change.diff) === change.diff && isCount (change.days) && change.days >= 1) {
                    changeElement.textContent = format (momentum.getAttribute ('data-change'), {
                        sign: change.diff > 0 ? '+' : (change.diff < 0 ? '\u2212' : ''),
                        diff: Math.abs (change.diff).toLocaleString (LOCALE),
                        days: change.days
                    });
                }
            }
            figures[i].hidden = false;
            shown++;
        }
        var people = data && data.version === 1 ? topContributors (data.topContributors) : [];
        var box = document.getElementById ('top-contributors');
        var list = box.querySelector ('ol');
        list.textContent = '';
        people.forEach (function (person) {
            var item = document.createElement ('li');
            var name = element ('span', 'name', person.name);
            if (person.role) {
                // The symbol after the name; its word is read out with the name and shown as a tooltip.
                var label = list.getAttribute ('data-role-' + person.role);
                var badge = element ('span', 'role');
                badge.title = list.getAttribute ('data-role-' + person.role + '-title') || label;
                badge.appendChild (roleIcon (person.role));
                badge.appendChild (element ('span', 'visually-hidden', label));
                name.appendChild (badge);
            }
            // Each count above 0 on its own, never their sum.
            var counts = document.createElement ('span');
            counts.className = 'counts';
            CONTRIBUTIONS.filter (function (kind) { return person[kind] > 0; }).forEach (function (kind, index) {
                if (index > 0) {
                    counts.appendChild (document.createTextNode (' · '));
                }
                var count = document.createElement ('span');
                count.textContent = countText (list, kind, person[kind]);
                counts.appendChild (count);
            });
            var panel = profile (list, person, person.login ? strings (ownLines[person.login.toLowerCase ()]) : [],
                sponsors.some (function (sponsor) { return person.login && sponsor.login.toLowerCase () === person.login.toLowerCase (); }));
            if (panel) {
                // The name and counts open the profile: a details element, so it works by keyboard
                // and screen reader as it is.
                var details = element ('details');
                var summary = element ('summary');
                summary.appendChild (name);
                summary.appendChild (counts);
                details.appendChild (summary);
                details.appendChild (panel);
                item.appendChild (details);
            } else {
                item.appendChild (name);
                item.appendChild (counts);
            }
            list.appendChild (item);
        });
        // The key to the symbols, for the roles the list shows, as a tooltip is no help on a phone.
        var key = document.getElementById ('contributor-roles');
        key.textContent = '';
        ROLES.filter (function (role) { return people.some (function (person) { return person.role === role; }); }).forEach (function (role) {
            var entry = element ('span', 'role-key');
            entry.appendChild (roleIcon (role));
            entry.appendChild (document.createTextNode (list.getAttribute ('data-role-' + role + '-title') || list.getAttribute ('data-role-' + role)));
            key.appendChild (entry);
        });
        key.hidden = !key.childNodes.length;
        box.hidden = people.length === 0;
        document.getElementById ('momentum-figures').hidden = shown === 0;
        renderSponsors (sponsors);
        momentum.hidden = shown === 0 && people.length === 0;
    }

    function start () {
        LOCALE = document.documentElement.lang || 'en';
        monthNames = (section.getAttribute ('data-months') || '').split (/\s+/);
        monthLabelPattern = section.getAttribute ('data-month-label') || monthLabelPattern;
        // The lines people wrote about their own work, from this site: none when it cannot be read.
        var own = fetch (PROFILES_URL).then (function (response) {
            return response.ok ? response.json () : {};
        }).then (function (file) {
            var lines = {};
            var profiles = file && file.profiles && typeof file.profiles === 'object' ? file.profiles : {};
            Object.keys (profiles).forEach (function (login) {
                if (LOGIN_PATTERN.test (login)) {
                    lines[login.toLowerCase ()] = strings (profiles[login]);
                }
            });
            return lines;
        }).catch (function () {
            return {};
        });
        // Through site.js's reader (TapirData), which turns to jsDelivr's copy when GitHub is slow.
        function read (url) {
            return window.TapirData ? window.TapirData.read (url, 'json') : fetch (url, { cache: 'no-cache' }).then (function (response) {
                if (!response.ok) {
                    throw new Error (String (response.status));
                }
                return response.json ();
            });
        }
        var sponsors = read (SPONSORS_URL).then (cleanSponsors).catch (function () {
            return [];
        });
        Promise.all ([read (COMMUNITY_URL), own, sponsors]).then (function (read) {
            var data = read[0];
            try {
                renderMomentum (data, read[1], read[2]);
            } catch (e) {
                momentum.hidden = true;
            }
            allMonths = readMonths (data);
            // The first frame already shows numbers: the read-out rests on the latest month.
            if (allMonths) {
                selected = allMonths.length - 1;
            }
            render ();
            // The box was hidden until now, so a link to it (from the About page) could not go there by itself.
            var support = document.getElementById ('support-people');
            if (window.location.hash === '#support-people' && !support.hidden) {
                support.scrollIntoView ();
            }
            listenToChart (document.getElementById ('growth-chart'));
            listenToLegend ();
            if (phone.addEventListener) {
                phone.addEventListener ('change', render);
            } else if (phone.addListener) {
                phone.addListener (render);
            }
        }).catch (function () {
            section.hidden = true;
            momentum.hidden = true;
        });
    }

    // The labels and the language are read from the page, so it starts once it is translated.
    if (window.TapirI18n && typeof window.TapirI18n.ready === 'function') {
        window.TapirI18n.ready (start);
    } else {
        start ();
    }
}) ();
