/* The Page links page (/page-links/): which page of this website links to which.

   Nothing is generated for it: each time it opens it reads the pages themselves, so it is never out of
   date. The pages are the ones this page's own footer links to (the footer lists every page, see
   branding/WEBSITE_STYLE.md), the ones sitemap.xml lists, and every page of the site those pages link
   to. Each page is read with fetch and parsed with DOMParser; its header (.site-header), footer
   (.site-footer) and breadcrumb (.crumb) are taken out, as they are the same on every page, and every
   link left that leads to another page of the site counts once per pair of pages. A link to a file
   (sitemap.xml, a .md copy, a download) or within the page does not count.

   For each page it shows how many other pages link to it, which, and how many clicks it is from the
   home page following those links only; the map puts each page under the header section its nav link
   marks with aria-current (the home page and the 404 page have none), and the table lists the pages
   least linked first.

   tools/check_site_lists.py counts the links the same way (check_page_links) and fails a pull request
   that leaves a page no other page's text links to: change both together. */
(function () {
    'use strict';

    const READ_AT_ONCE = 6;
    // A column of the map holds at most this many pages; a larger section goes on in the next column.
    const COLUMN_PAGES = 8;
    const NODE_W = 156, NODE_H = 46, GAP_X = 24, GAP_Y = 12, TOP = 40, LEFT = 8;
    const SVG = 'http://www.w3.org/2000/svg';

    const root = new URL ('../', location.href);
    const t = text => (window.TapirI18n ? window.TapirI18n.t (text) : text);

    // The page a link leads to, as a path from the site root ('' for the home page), or null when it
    // leads to a file, another site or the same page's anchors only.
    function pageOf (href, base) {
        let url;
        try {
            url = new URL (href, base);
        } catch (e) {
            return null;
        }
        if (url.origin !== root.origin || !url.pathname.startsWith (root.pathname)) {
            return null;
        }
        let path = url.pathname.slice (root.pathname.length);
        if (path === 'index.html' || path.endsWith ('/index.html')) {
            path = path.slice (0, -'index.html'.length);
        }
        if (path.split ('/')[0] === 'assets' || !(path === '' || path.endsWith ('/') || path === '404.html')) {
            return null;
        }
        return path;
    }

    function text (node) {
        return node ? node.textContent.replace (/\s+/g, ' ').trim () : '';
    }

    function read (path) {
        return fetch (new URL (path, root), { cache: 'no-cache' }).then (response => {
            if (!response.ok) {
                throw new Error (response.status + ' ' + path);
            }
            return response.text ();
        }).then (html => {
            const doc = new DOMParser ().parseFromString (html, 'text/html');
            const base = new URL (path, root);
            const nav = doc.querySelector ('.site-header [aria-current]');
            const crumb = text (doc.querySelector ('.crumb')).split ('/').pop ().trim ();
            doc.querySelectorAll ('.site-header, .site-footer, .crumb').forEach (node => node.remove ());
            const links = new Set ();
            doc.querySelectorAll ('a[href]').forEach (a => {
                const target = pageOf (a.getAttribute ('href'), base);
                if (target !== null && target !== path) {
                    links.add (target);
                }
            });
            return {
                path: path,
                section: nav ? pageOf (nav.getAttribute ('href'), base) : null,
                crumb: crumb,
                title: text (doc.querySelector ('title')).replace (/\s*\|\s*Tapir$/, ''),
                links: links
            };
        });
    }

    function readSitemap () {
        return fetch (new URL ('sitemap.xml', root)).then (r => (r.ok ? r.text () : '')).then (xml => {
            const doc = new DOMParser ().parseFromString (xml, 'application/xml');
            return Array.from (doc.getElementsByTagName ('loc')).map (loc => {
                const url = new URL (loc.textContent.trim ());
                return pageOf (url.pathname.replace (/^\//, ''), root);
            }).filter (path => path !== null);
        }).catch (() => []);
    }

    // Every page, read READ_AT_ONCE at a time; each page's links add the pages it leads to.
    function readAll (start) {
        const pages = new Map ();
        const queue = [];
        const add = path => {
            if (!pages.has (path)) {
                pages.set (path, null);
                queue.push (path);
            }
        };
        start.forEach (add);
        return new Promise (resolve => {
            let running = 0;
            const next = () => {
                while (running < READ_AT_ONCE && queue.length) {
                    const path = queue.shift ();
                    running += 1;
                    read (path).then (page => {
                        pages.set (path, page);
                        page.links.forEach (add);
                    }, () => {
                        pages.delete (path);
                    }).then (() => {
                        running -= 1;
                        next ();
                    });
                }
                if (!running && !queue.length) {
                    resolve (pages);
                }
            };
            next ();
        });
    }

    function svg (tag, attrs, parent) {
        const node = document.createElementNS (SVG, tag);
        Object.keys (attrs).forEach (key => node.setAttribute (key, attrs[key]));
        if (parent) {
            parent.appendChild (node);
        }
        return node;
    }

    function html (tag, attrs, ...children) {
        const node = document.createElement (tag);
        Object.keys (attrs || {}).forEach (key => {
            if (key === 'text') {
                node.textContent = attrs[key];
            } else {
                node.setAttribute (key, attrs[key]);
            }
        });
        children.forEach (child => node.append (child));
        return node;
    }

    function format (template, value) {
        return t (template).replace ('{n}', Number (value).toLocaleString (window.TapirI18n ? window.TapirI18n.language : undefined));
    }

    function show (pages) {
        // The names: the footer's (translated with the rest of the footer), else the header's, else the
        // last part of the page's breadcrumb (pagelinks.js translates those), else its title.
        const names = new Map ([['', t ('Home')]]);
        const footer = document.querySelector ('.site-footer');
        footer.querySelectorAll ('a[href]').forEach (a => {
            const path = pageOf (a.getAttribute ('href'), location.href);
            if (path !== null && !a.hash && !names.has (path)) {
                names.set (path, text (a));
            }
        });
        const inFooter = new Set (names.keys ());
        inFooter.delete ('');
        const nav = Array.from (document.querySelectorAll ('.site-header .site-nav a[href]'))
            .map (a => ({ path: pageOf (a.getAttribute ('href'), location.href), name: text (a) }));
        const inNav = new Set (nav.map (n => n.path));
        const list = Array.from (pages.values ()).filter (Boolean);
        nav.forEach (n => {
            if (!names.has (n.path)) {
                names.set (n.path, n.name);
            }
        });
        list.forEach (page => {
            if (!names.has (page.path)) {
                names.set (page.path, page.crumb ? t (page.crumb) : page.title || '/' + page.path);
            }
        });
        const name = path => names.get (path);
        const into = new Map (list.map (page => [page.path, []]));
        let linkCount = 0;
        list.forEach (page => page.links.forEach (target => {
            if (into.has (target)) {
                into.get (target).push (page.path);
                linkCount += 1;
            }
        }));
        into.forEach (from => from.sort ((a, b) => name (a).localeCompare (name (b))));

        // Clicks from the home page, through the pages' text only.
        const clicks = new Map ([['', 0]]);
        const queue = [''];
        while (queue.length) {
            const path = queue.shift ();
            const page = pages.get (path);
            (page ? Array.from (page.links) : []).forEach (target => {
                if (into.has (target) && !clicks.has (target)) {
                    clicks.set (target, clicks.get (path) + 1);
                    queue.push (target);
                }
            });
        }

        // The ones a reader is meant to reach: not the 404 page, not the home page.
        // the pages the header links to are one click from every page, so they are never hard to find.
        const counted = list.filter (page => page.path !== '' && page.path !== '404.html');
        const weak = counted.filter (page => !inNav.has (page.path));
        const none = weak.filter (page => !into.get (page.path).length);
        const one = weak.filter (page => into.get (page.path).length === 1);
        const figure = (key, value) => {
            document.querySelector ('[data-pl="' + key + '"]').textContent = Number (value).toLocaleString ();
        };
        figure ('pages', list.length);
        figure ('links', linkCount);
        figure ('none', none.length);
        figure ('one', one.length);
        document.getElementById ('pl-status').textContent = format ('Read from {n} pages of this website just now.', list.length);

        drawMap (list, nav, name, into, clicks, inNav, inFooter);
        fillTable (counted, nav, name, into, clicks, inNav);
    }

    function sectionName (page, nav) {
        const section = nav.find (n => n.path === page.section);
        return section ? section.name : '';
    }

    function strength (count) {
        return count === 0 ? 'none' : count === 1 ? 'one' : '';
    }

    function drawMap (list, nav, name, into, clicks, inNav, inFooter) {
        const map = document.getElementById ('pl-map');
        const detail = document.getElementById ('pl-detail');
        // Columns: the home page, then the header's sections in its order, then pages under none.
        const groups = [{ name: t ('Home'), pages: list.filter (p => p.path === '') }]
            .concat (nav.map (n => ({ name: n.name, pages: list.filter (p => p.path !== '' && p.section === n.path) })))
            .concat ([{ name: t ('Other'), pages: list.filter (p => p.path !== '' && !nav.some (n => n.path === p.section)) }])
            .filter (g => g.pages.length);
        const position = new Map ();
        const heads = [];
        let column = 0, rows = 0;
        groups.forEach (group => {
            group.pages.sort ((a, b) => (inNav.has (b.path) - inNav.has (a.path)) || a.path.localeCompare (b.path));
            for (let i = 0; i < group.pages.length; i += COLUMN_PAGES) {
                heads.push ({ column: column, name: i ? '' : group.name });
                group.pages.slice (i, i + COLUMN_PAGES).forEach ((page, row) => {
                    position.set (page.path, { x: LEFT + column * (NODE_W + GAP_X), y: TOP + row * (NODE_H + GAP_Y), column: column });
                    rows = Math.max (rows, row + 1);
                });
                column += 1;
            }
        });
        const width = LEFT * 2 + column * (NODE_W + GAP_X) - GAP_X;
        const height = TOP + rows * (NODE_H + GAP_Y);
        map.setAttribute ('viewBox', '0 0 ' + width + ' ' + height);
        map.setAttribute ('width', width);
        map.setAttribute ('height', height);
        map.textContent = '';
        heads.forEach (head => {
            svg ('text', { class: 'pl-col', x: LEFT + head.column * (NODE_W + GAP_X), y: 20 }, map).textContent = head.name;
        });
        const edges = svg ('g', { class: 'pl-edges', 'aria-hidden': 'true' }, map);
        const curve = (from, to) => {
            const a = position.get (from), b = position.get (to);
            const y1 = a.y + NODE_H / 2, y2 = b.y + NODE_H / 2;
            if (a.column === b.column) {
                const x = a.x + NODE_W, bend = 12 + Math.abs (y2 - y1) * 0.2;
                return 'M' + x + ' ' + y1 + 'C' + (x + bend) + ' ' + y1 + ',' + (x + bend) + ' ' + y2 + ',' + x + ' ' + y2;
            }
            const right = b.column > a.column;
            const x1 = right ? a.x + NODE_W : a.x, x2 = right ? b.x : b.x + NODE_W, m = (x2 - x1) * 0.45;
            return 'M' + x1 + ' ' + y1 + 'C' + (x1 + m) + ' ' + y1 + ',' + (x2 - m) + ' ' + y2 + ',' + x2 + ' ' + y2;
        };
        list.forEach (page => page.links.forEach (target => {
            if (position.has (target)) {
                svg ('path', { class: 'pl-edge', d: curve (page.path, target), 'data-from': page.path, 'data-to': target }, edges);
            }
        }));
        const nodes = new Map ();
        list.forEach (page => {
            const p = position.get (page.path);
            const count = into.get (page.path).length;
            const special = page.path === '' || page.path === '404.html';
            const node = svg ('g', {
                class: 'pl-node ' + (inNav.has (page.path) ? 'nav' : special ? '' : strength (count)),
                tabindex: '0', role: 'button', 'aria-pressed': 'false', 'data-path': page.path,
                'aria-label': special ? name (page.path) : name (page.path) + ': ' + format (count === 1 ? '{n} page links to it' : '{n} pages link to it', count)
            }, map);
            svg ('rect', { x: p.x, y: p.y, width: NODE_W, height: NODE_H, rx: 8 }, node);
            // the name on one line, or two when it is too long, the second shortened with an ellipsis
            // until it leaves room for the count (the title has the whole name)
            const room = NODE_W - (special ? 20 : 44);
            const label = svg ('text', { class: 'pl-name', x: p.x + 10, y: p.y + NODE_H / 2 + 5 }, node);
            const line = (y) => svg ('tspan', { x: p.x + 10, y: y }, label);
            const first = line (p.y + NODE_H / 2 + 5);
            const words = name (page.path).split (' ');
            first.textContent = words.join (' ');
            if (words.length === 1) {
                let rest = words[0];
                while (rest.length > 1 && first.getComputedTextLength () > room) {
                    rest = rest.slice (0, -1);
                    first.textContent = rest + '…';
                }
            } else if (first.getComputedTextLength () > room) {
                first.setAttribute ('y', p.y + NODE_H / 2 - 3);
                const second = line (p.y + NODE_H / 2 + 13);
                let cut = words.length - 1;
                first.textContent = words.slice (0, cut).join (' ');
                while (cut > 1 && first.getComputedTextLength () > room) {
                    cut -= 1;
                    first.textContent = words.slice (0, cut).join (' ');
                }
                let rest = words.slice (cut).join (' ');
                second.textContent = rest;
                while (rest.length > 1 && second.getComputedTextLength () > room) {
                    rest = rest.slice (0, -1);
                    second.textContent = rest.trim () + '…';
                }
            }
            if (!special) {
                svg ('text', { class: 'pl-count', x: p.x + NODE_W - 10, y: p.y + NODE_H / 2 + 5, 'text-anchor': 'end' }, node).textContent = count;
            }
            svg ('title', {}, node).textContent = name (page.path) + ' (/' + page.path + ')';
            nodes.set (page.path, node);
        });

        let selected = null;
        const chips = paths => {
            if (!paths.length) {
                return html ('p', { class: 'muted', text: t ('None.') });
            }
            const list = html ('ul', { class: 'pl-chips' });
            paths.forEach (path => list.append (html ('li', {}, html ('button', { type: 'button', class: 'chip', 'data-path': path, text: name (path) }))));
            return list;
        };
        const select = path => {
            selected = path === selected ? null : path;
            map.classList.toggle ('picked', selected !== null);
            const page = selected === null ? null : list.find (p => p.path === selected);
            nodes.forEach ((node, key) => {
                node.setAttribute ('aria-pressed', String (key === selected));
                node.classList.toggle ('near', page !== null && (page.links.has (key) || into.get (selected).includes (key)));
            });
            map.querySelectorAll ('.pl-edge').forEach (edge => {
                edge.classList.toggle ('in', edge.dataset.to === selected);
                edge.classList.toggle ('out', edge.dataset.from === selected);
            });
            detail.textContent = '';
            if (!page) {
                detail.append (html ('p', { class: 'muted', text: t ('Pick a page on the map, or in the list below, to see its links.') }));
                return;
            }
            const from = into.get (selected);
            const to = Array.from (page.links).filter (path => into.has (path)).sort ((a, b) => name (a).localeCompare (name (b)));
            const facts = [];
            const section = sectionName (page, nav);
            if (section) {
                facts.push (section);
            }
            const steps = clicks.get (selected);
            facts.push (steps === undefined ? t ('Not reached from the home page through the pages\' text')
                : steps === 0 ? t ('The home page') : format (steps === 1 ? '{n} click from the home page' : '{n} clicks from the home page', steps));
            facts.push (inFooter.has (selected) ? t ('In the footer') : t ('Not in the footer'));
            detail.append (
                html ('div', {},
                    html ('h3', {}, html ('a', { href: '../' + selected, text: name (selected) })),
                    html ('p', { class: 'muted', text: facts.join (' · ') })),
                html ('div', {}, html ('h4', { text: format ('Linked from {n}', from.length) }), chips (from)),
                html ('div', {}, html ('h4', { text: format ('Links to {n}', to.length) }), chips (to)));
        };
        map.addEventListener ('click', event => {
            const node = event.target.closest ('.pl-node');
            select (node ? node.dataset.path : selected);
        });
        map.addEventListener ('keydown', event => {
            const node = event.target.closest ('.pl-node');
            if (node && (event.key === 'Enter' || event.key === ' ')) {
                event.preventDefault ();
                select (node.dataset.path);
            }
        });
        document.addEventListener ('click', event => {
            const chip = event.target.closest ('.pl-detail button[data-path]');
            if (chip) {
                selected = null;
                select (chip.dataset.path);
                const node = nodes.get (chip.dataset.path);
                if (node) {
                    node.focus ({ preventScroll: true });
                    document.getElementById ('the-map').scrollIntoView ({ block: 'start' });
                }
            }
        });
        select (null);
    }

    function fillTable (counted, nav, name, into, clicks, inNav) {
        const rows = document.getElementById ('pl-rows');
        rows.textContent = '';
        const ordered = counted.slice ().sort ((a, b) => (inNav.has (a.path) - inNav.has (b.path))
            || (into.get (a.path).length - into.get (b.path).length)
            || ((clicks.has (b.path) ? clicks.get (b.path) : 99) - (clicks.has (a.path) ? clicks.get (a.path) : 99))
            || name (a.path).localeCompare (name (b.path)));
        const cell = (label, attrs, ...children) => html ('td', Object.assign ({ 'data-label': t (label) }, attrs), ...children);
        ordered.forEach (page => {
            const from = into.get (page.path);
            const steps = clicks.get (page.path);
            const header = inNav.has (page.path);
            const sources = from.map (name).join (', ');
            rows.append (html ('tr', {},
                cell ('Page', { class: 'cell-script' }, html ('a', { href: '../' + page.path, text: name (page.path) })),
                cell ('Section', {}, sectionName (page, nav)),
                cell ('Linked from', { class: 'num ' + (header ? '' : strength (from.length)) }, String (from.length)),
                cell ('The pages that link to it', {}, header ? (sources ? sources + ' ' : '') : sources,
                    header ? html ('span', { class: 'muted', text: t ('(and the header of every page)') })
                        : from.length ? '' : html ('span', { class: 'muted', text: t ('None, only the footer') })),
                cell ('Clicks from the home page', { class: 'num' }, steps === undefined ? html ('span', { class: 'muted', text: '–' }) : String (steps))));
        });
    }

    function start () {
        const footerPages = Array.from (document.querySelectorAll ('.site-footer a[href]'))
            .map (a => pageOf (a.getAttribute ('href'), location.href)).filter (path => path !== null);
        readSitemap ().then (sitemap => readAll ([''].concat (footerPages, sitemap))).then (pages => {
            if (![...pages.values ()].some (Boolean)) {
                throw new Error ('no page');
            }
            show (pages);
        }).catch (() => {
            document.getElementById ('pl-status').textContent = t ('The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.');
        });
    }

    document.addEventListener ('DOMContentLoaded', () => {
        if (window.TapirI18n) {
            window.TapirI18n.ready (start);
        } else {
            start ();
        }
    });
}) ();
