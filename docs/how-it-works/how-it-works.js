/* How Tapir works (/how-it-works/): the finder of "Where things live" (#repo), and the map's boxes that open it.

   The finder is in the page's HTML, one .finder-panel per piece of Tapir (#find-<piece>), each with its
   folders and files, so every text is translated like the rest of the page (assets/i18n/README.md) and,
   without this script, every panel shows. This script shows one panel at a time: the one its chip, a box
   of the map (a link to #find-<piece>) or the address's #find-<piece> names, the Tapir Add-On's first.

   A file of a panel is a button (.finder-item with data-code-file, the path in the repository,
   data-code-at, the text of the line to start at, the first line when it has none, and data-code-lines,
   how many lines to show). Pressing it reads the file from main on GitHub (window.TapirData.read, which
   also tries jsDelivr's copy) and shows those lines in the panel's code box, numbered, with a link to
   them on GitHub. The line is found by its text, not its number, so the finder follows the code as it
   moves; tools/check_site_lists.py fails a pull request after which a data-code-at is no longer in its
   file. A file that cannot be read, or no longer has the line, shows the box's message and links to the
   whole file. */
(function () {
    'use strict';

    var REPO = 'https://github.com/ENZYME-APD/tapir-archicad-automation';
    var RAW = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/main/';
    var PREFIX = 'find-';
    var files = {};

    function reducedMotion () {
        var motion = document.documentElement.getAttribute ('data-motion');
        if (motion === 'reduced') {
            return true;
        }
        return motion !== 'full' && window.matchMedia && matchMedia ('(prefers-reduced-motion: reduce)').matches;
    }

    function readFile (path) {
        if (!files[path]) {
            var read = window.TapirData ? window.TapirData.read (RAW + path, 'text') : Promise.reject (new Error ('no TapirData'));
            files[path] = read.catch (function (error) {
                delete files[path];
                throw error;
            });
        }
        return files[path];
    }

    // The lines to show: from the line that contains at (the first when at is empty), count of them,
    // tabs as four spaces, the indentation they share taken off and the empty lines at the end dropped.
    function excerpt (text, at, count) {
        var lines = text.replace (/\r\n?/g, '\n').split ('\n');
        var start = 0;
        if (at) {
            start = -1;
            for (var i = 0; i < lines.length; i++) {
                if (lines[i].indexOf (at) !== -1) {
                    start = i;
                    break;
                }
            }
            if (start < 0) {
                return null;
            }
        }
        var shown = lines.slice (start, start + count).map (function (line) {
            return line.replace (/\t/g, '    ').replace (/\s+$/, '');
        });
        while (shown.length > 1 && shown[shown.length - 1] === '') {
            shown.pop ();
        }
        var indent = null;
        shown.forEach (function (line) {
            if (line !== '') {
                var own = line.match (/^ */)[0].length;
                indent = indent === null ? own : Math.min (indent, own);
            }
        });
        return { first: start + 1, lines: shown.map (function (line) { return line.slice (indent || 0); }) };
    }

    function fileUrl (path, first, last) {
        var url = REPO + '/blob/main/' + path;
        if (!first) {
            return url;
        }
        // GitHub shows a Markdown file rendered, where line anchors do nothing: ask for its text.
        return url + (/\.md$/i.test (path) ? '?plain=1' : '') + '#L' + first + (last > first ? '-L' + last : '');
    }

    function show (button) {
        var panel = button.closest ('.finder-panel');
        var box = panel && panel.querySelector ('.finder-code');
        if (!box) {
            return;
        }
        panel.querySelectorAll ('.finder-item[data-code-file]').forEach (function (item) {
            item.setAttribute ('aria-pressed', item === button ? 'true' : 'false');
        });
        var path = button.getAttribute ('data-code-file');
        var at = button.getAttribute ('data-code-at') || '';
        var count = parseInt (button.getAttribute ('data-code-lines'), 10) || 12;
        var where = box.querySelector ('.finder-where');
        var open = box.querySelector ('.finder-open');
        var code = box.querySelector ('pre code');
        var pre = box.querySelector ('pre');
        var missing = box.querySelector ('.finder-missing');
        var name = path.split ('/').pop ();
        box.setAttribute ('data-showing', path + '\n' + at);
        where.textContent = name;
        open.href = fileUrl (path);
        box.classList.add ('loading');

        function failed () {
            if (box.getAttribute ('data-showing') !== path + '\n' + at) {
                return;
            }
            box.classList.remove ('loading');
            code.textContent = '';
            pre.hidden = true;
            missing.hidden = false;
        }

        readFile (path).then (function (text) {
            if (box.getAttribute ('data-showing') !== path + '\n' + at) {
                return;
            }
            var part = excerpt (text, at, count);
            if (!part) {
                failed ();
                return;
            }
            var last = part.first + part.lines.length - 1;
            where.textContent = name + ':' + part.first + (last > part.first ? '–' + last : '');
            open.href = fileUrl (path, part.first, last);
            code.textContent = '';
            part.lines.forEach (function (line, index) {
                var row = document.createElement ('span');
                row.className = 'ln-row';
                var number = document.createElement ('span');
                number.className = 'ln';
                number.setAttribute ('aria-hidden', 'true');
                number.textContent = String (part.first + index);
                row.appendChild (number);
                row.appendChild (document.createTextNode (line));
                code.appendChild (row);
            });
            box.classList.remove ('loading');
            missing.hidden = true;
            pre.hidden = false;
        }, failed);
    }

    function init () {
        var finder = document.querySelector ('.finder');
        if (!finder) {
            return;
        }
        var chips = Array.prototype.slice.call (finder.querySelectorAll ('.finder-chips .chip'));
        var panels = Array.prototype.slice.call (finder.querySelectorAll ('.finder-panel'));
        var boxes = Array.prototype.slice.call (document.querySelectorAll ('.map a[href^="#' + PREFIX + '"]'));
        if (!chips.length || !panels.length) {
            return;
        }

        function topicOf (hash) {
            var id = (hash || '').replace (/^#/, '');
            return id.indexOf (PREFIX) === 0 && document.getElementById (id) ? id.slice (PREFIX.length) : null;
        }

        function pick (topic) {
            chips.forEach (function (chip) {
                chip.setAttribute ('aria-pressed', chip.getAttribute ('data-topic') === topic ? 'true' : 'false');
            });
            var panel = null;
            panels.forEach (function (each) {
                var on = each.id === PREFIX + topic;
                each.hidden = !on;
                if (on) {
                    panel = each;
                }
            });
            boxes.forEach (function (box) {
                if (box.getAttribute ('href') === '#' + PREFIX + topic) {
                    box.setAttribute ('aria-current', 'true');
                } else {
                    box.removeAttribute ('aria-current');
                }
            });
            if (panel && panel.querySelector ('.finder-code') && !panel.querySelector ('.finder-code[data-showing]')) {
                var first = panel.querySelector ('.finder-item[data-code-file]');
                if (first) {
                    show (first);
                }
            }
            return panel;
        }

        function go (topic, scrollTo) {
            pick (topic);
            if (location.hash !== '#' + PREFIX + topic && window.history && history.pushState) {
                history.pushState (null, '', '#' + PREFIX + topic);
            }
            if (scrollTo) {
                scrollTo.scrollIntoView ({ behavior: reducedMotion () ? 'auto' : 'smooth', block: 'start' });
            }
        }

        chips.forEach (function (chip) {
            chip.addEventListener ('click', function () {
                go (chip.getAttribute ('data-topic'), null);
            });
        });
        boxes.forEach (function (box) {
            box.addEventListener ('click', function (event) {
                if (event.button !== 0 || event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) {
                    return;
                }
                event.preventDefault ();
                go (box.getAttribute ('href').slice (1 + PREFIX.length), finder);
            });
        });
        finder.addEventListener ('click', function (event) {
            var item = event.target.closest ('.finder-item[data-code-file]');
            if (!item) {
                return;
            }
            show (item);
            var box = item.closest ('.finder-panel').querySelector ('.finder-code');
            var rect = box.getBoundingClientRect ();
            if (rect.top > window.innerHeight - 80 || rect.bottom < 0) {
                box.scrollIntoView ({ behavior: reducedMotion () ? 'auto' : 'smooth', block: 'nearest' });
            }
        });
        window.addEventListener ('popstate', function () {
            pick (topicOf (location.hash) || chips[0].getAttribute ('data-topic'));
        });

        var start = topicOf (location.hash);
        var panel = pick (start || chips[0].getAttribute ('data-topic'));
        finder.classList.add ('finder-ready');
        if (start && panel) {
            // The browser jumped to the panel before the others were hidden: go to it again.
            var jump = function () { panel.scrollIntoView ({ block: 'start' }); };
            if (window.TapirI18n) {
                window.TapirI18n.ready (jump);
            } else {
                jump ();
            }
        }
    }

    if (document.readyState === 'loading') {
        document.addEventListener ('DOMContentLoaded', init);
    } else {
        init ();
    }
}) ();
