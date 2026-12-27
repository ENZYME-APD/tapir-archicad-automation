/* Pager (/pager/): which page of this website links to which, and what to link next.

   Nothing is generated for it: each time it opens it reads the pages themselves, so it is never out of
   date. The pages are the ones this page's own footer links to (the footer lists every page, see
   branding/WEBSITE_STYLE.md), the ones sitemap.xml lists, and every page of the site those pages link
   to. Each page is read with fetch and parsed with DOMParser; its header (.site-header), footer
   (.site-footer) and breadcrumb (.crumb) are taken out, as they are the same on every page, and every
   link left that leads to another page of the site counts once per pair of pages. A link to a file
   (sitemap.xml, a .md copy, a download) or within the page does not count.

   It first lists what to fix (#pl-todo): the pages no other page, or only one, links to, the pages whose
   text links to no other page, and the pages three clicks or more from the home page (or out of its
   reach) through the pages' text, each with up to three pages where a link would fit (suggest: first
   the pages on the other side of a link that goes only one way, then the other pages of its section).
   The map puts each page under the header section its nav link marks with aria-current (the home page
   and the 404 page have none) and draws a page's links only while it is pointed at or picked, as all of
   them at once are a tangle; on a phone the sections go one under the other and the pages at the other
   end of the links light up instead. The table lists every page, least linked first.

   tools/check_site_lists.py counts the links the same way (check_page_links) and fails a pull request
   that leaves a page no other page's text links to: change both together. */
(function () {
    'use strict';

    const READ_AT_ONCE = 6;
    // A column of the map holds at most this many pages; a larger section goes on in the next column.
    const COLUMN_PAGES = 8;
    const NODE_W = 156, NODE_H = 46, GAP_X = 24, GAP_Y = 12, TOP = 52, LEFT = 8, LANE = 36;
    // Narrower than this (a phone), the sections go one under the other, with pages at least NARROW_NODE_W wide.
    const NARROW = 720, NARROW_NODE_W = 140;
    // A page this many clicks or more from the home page, through the pages' text, is far.
    const FAR = 3;
    // At most this many pages where a link would fit, for each thing to fix.
    const SUGGEST = 3;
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
        // last part of the page's breadcrumb (the pager.js dictionaries translate those), else its title.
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

        const out = new Map (list.map (page => [page.path, Array.from (page.links).filter (path => into.has (path) && path !== page.path)]));

        // The ones a reader is meant to reach: not the 404 page, not the home page.
        // The pages the header links to are one click from every page, so they are never hard to find.
        const counted = list.filter (page => page.path !== '' && page.path !== '404.html');
        const weak = counted.filter (page => !inNav.has (page.path));
        const none = weak.filter (page => !into.get (page.path).length);
        const one = weak.filter (page => into.get (page.path).length === 1);
        const dead = counted.filter (page => !out.get (page.path).length);
        const figure = (key, value) => {
            document.querySelector ('[data-pl="' + key + '"]').textContent = Number (value).toLocaleString (window.TapirI18n ? window.TapirI18n.language : undefined);
        };
        figure ('pages', list.length);
        figure ('none', none.length);
        figure ('one', one.length);
        figure ('dead', dead.length);
        document.getElementById ('pl-status').textContent = t ('Read just now: {links} links between {pages} pages.')
            .replace ('{links}', Number (linkCount).toLocaleString (window.TapirI18n ? window.TapirI18n.language : undefined))
            .replace ('{pages}', Number (list.length).toLocaleString (window.TapirI18n ? window.TapirI18n.language : undefined));

        const site = { list: list, nav: nav, name: name, into: into, out: out, clicks: clicks, inNav: inNav, inFooter: inFooter };
        const map = drawMap (site);
        fillTodo (site, counted, map);
        fillTable (site, counted);
    }

    function sectionName (page, nav) {
        const section = nav.find (n => n.path === page.section);
        return section ? section.name : '';
    }

    function strength (count) {
        return count === 0 ? 'none' : count === 1 ? 'one' : '';
    }

    // Where a link would fit. For a page few pages link to: the pages it links to that do not link back,
    // then the other pages of its section. For a page that links nowhere: the pages that link to it, then
    // the other pages of its section. Never a page that already has that link, the home page or the 404
    // page; pages whose text has the most links come first among equals, as a list of links takes one more.
    function suggest (site, page, way) {
        const linked = way === 'in' ? site.into.get (page.path) : site.out.get (page.path);
        const other = way === 'in' ? site.out.get (page.path) : site.into.get (page.path);
        return site.list.filter (q => q.path !== page.path && q.path !== '' && q.path !== '404.html' && !linked.includes (q.path))
            .map (q => ({ path: q.path, score: (other.includes (q.path) ? 2 : 0) + (q.section && q.section === page.section ? 1 : 0) }))
            .filter (q => q.score > 0)
            .sort ((a, b) => (b.score - a.score) || (site.out.get (b.path).length - site.out.get (a.path).length)
                || site.name (a.path).localeCompare (site.name (b.path)))
            .slice (0, SUGGEST)
            .map (q => q.path);
    }

    function fillTodo (site, counted, map) {
        const box = document.getElementById ('pl-todo');
        const name = site.name;
        const items = [];
        counted.forEach (page => {
            const from = site.into.get (page.path);
            const steps = site.clicks.get (page.path);
            const reasons = [];
            let rank = 9, way = null;
            if (!site.inNav.has (page.path) && from.length < 2) {
                reasons.push (from.length ? t ('Only {page} links to it.').replace ('{page}', name (from[0]))
                    : t ('No other page links to it, only the footer.'));
                rank = from.length ? 2 : 0;
                way = 'in';
            }
            if (!site.out.get (page.path).length) {
                reasons.push (t ('Its text links to no other page: a reader who arrives here has only the header and the footer.'));
                rank = Math.min (rank, 1);
                way = way || 'out';
            }
            if (!site.inNav.has (page.path) && (steps === undefined || steps >= FAR)) {
                reasons.push (steps === undefined ? t ('Not reached from the home page through the pages\' text.')
                    : format ('{n} clicks from the home page.', steps));
                rank = Math.min (rank, 3);
                way = way || 'in';
            }
            if (reasons.length) {
                items.push ({ page: page, reasons: reasons, rank: rank, way: way });
            }
        });
        items.sort ((a, b) => (a.rank - b.rank) || (site.into.get (a.page.path).length - site.into.get (b.page.path).length)
            || name (a.page.path).localeCompare (name (b.page.path)));
        box.textContent = '';
        if (!items.length) {
            box.append (html ('p', { class: 'callout' }, html ('strong', { class: 'callout-label', text: t ('Nothing to fix.') }),
                ' ' + t ('Every page has at least two ways in and one way on, all within two clicks of the home page.')));
            return;
        }
        const list = html ('ol', { class: 'pl-todo' });
        items.forEach (item => {
            const path = item.page.path;
            const places = suggest (site, item.page, item.way);
            const where = item.way === 'in' ? t ('A link to it would fit on') : t ('It could link to');
            list.append (html ('li', {},
                html ('h3', {}, html ('a', { href: '../' + path, text: name (path) })),
                html ('p', { class: 'pl-why' }, item.reasons.join (' ')),
                places.length ? html ('p', { class: 'pl-where' }, html ('span', { class: 'muted', text: where + ' ' }),
                    ...places.flatMap ((place, i) => [i ? ', ' : '', html ('a', { href: '../' + place, text: name (place) })])) : '',
                html ('button', { type: 'button', class: 'chip', 'data-path': path, 'data-map': '', text: t ('Show on the map') })));
        });
        box.append (list);
        box.addEventListener ('click', event => {
            const button = event.target.closest ('button[data-map]');
            if (button) {
                map.pick (button.dataset.path);
            }
        });
    }

    function drawMap (site) {
        const { list, nav, name, into, out, clicks, inNav, inFooter } = site;
        const map = document.getElementById ('pl-map');
        const wrap = map.parentNode;
        const detail = document.getElementById ('pl-detail');
        // The home page, then the header's sections in its order, then pages under none.
        const groups = [{ name: t ('Home'), pages: list.filter (p => p.path === '') }]
            .concat (nav.map (n => ({ name: n.name, pages: list.filter (p => p.path !== '' && p.section === n.path) })))
            .concat ([{ name: t ('Other'), pages: list.filter (p => p.path !== '' && !nav.some (n => n.path === p.section)) }])
            .filter (g => g.pages.length);
        groups.forEach (group => group.pages.sort ((a, b) => (inNav.has (b.path) - inNav.has (a.path)) || a.path.localeCompare (b.path)));

        // Wide: one column per section, side by side, with a page's links drawn as curves.
        const layoutWide = () => {
            const position = new Map ();
            const heads = [];
            let column = 0, rows = 0;
            groups.forEach (group => {
                for (let i = 0; i < group.pages.length; i += COLUMN_PAGES) {
                    heads.push ({ x: LEFT + column * (NODE_W + GAP_X), y: 20, name: i ? '' : group.name });
                    group.pages.slice (i, i + COLUMN_PAGES).forEach ((page, row) => {
                        position.set (page.path, { x: LEFT + column * (NODE_W + GAP_X), y: TOP + row * (NODE_H + GAP_Y), column: column });
                        rows = Math.max (rows, row + 1);
                    });
                    column += 1;
                }
            });
            return { position: position, heads: heads, w: NODE_W, width: LEFT * 2 + column * (NODE_W + GAP_X), height: TOP + rows * (NODE_H + GAP_Y) };
        };
        // Narrow (a phone): the sections one under the other, each page as wide as the columns that fit
        // allow, and no curves, which would cross the whole map: the pages at the other end of a link
        // light up instead (.from, .to), as they do on the wide map too.
        const layoutNarrow = room => {
            const columns = Math.max (1, Math.floor ((room - 2 * LEFT + GAP_Y) / (NARROW_NODE_W + GAP_Y)));
            const w = Math.floor ((room - 2 * LEFT - (columns - 1) * GAP_Y) / columns);
            const position = new Map ();
            const heads = [];
            let y = 0;
            groups.forEach (group => {
                heads.push ({ x: LEFT, y: y + 20, name: group.name });
                y += 32;
                group.pages.forEach ((page, i) => {
                    position.set (page.path, { x: LEFT + (i % columns) * (w + GAP_Y), y: y + Math.floor (i / columns) * (NODE_H + GAP_Y) });
                });
                y += Math.ceil (group.pages.length / columns) * (NODE_H + GAP_Y) + 8;
            });
            return { position: position, heads: heads, w: w, width: room, height: y };
        };

        let nodes = new Map ();
        let selected = null;
        let laidOut = '';
        // Draw the map for the room it has, again only when that changes (a turned phone, a resized window).
        const render = () => {
            const style = getComputedStyle (wrap);
            const room = Math.floor (wrap.clientWidth - parseFloat (style.paddingLeft) - parseFloat (style.paddingRight));
            const narrow = room > 0 && room < NARROW;
            const key = narrow ? String (room) : 'wide';
            if (key === laidOut) {
                return;
            }
            laidOut = key;
            const { position, heads, w, width, height } = narrow ? layoutNarrow (room) : layoutWide ();
            map.classList.toggle ('narrow', narrow);
            detail.classList.toggle ('sheet', narrow);
            map.setAttribute ('viewBox', '0 0 ' + width + ' ' + height);
            map.setAttribute ('width', width);
            map.setAttribute ('height', height);
            map.textContent = '';
            heads.forEach (head => {
                svg ('text', { class: 'pl-col', x: head.x, y: head.y }, map).textContent = head.name;
            });
            if (!narrow) {
                const edges = svg ('g', { class: 'pl-edges', 'aria-hidden': 'true' }, map);
                // A link to the next column, or within one, is a direct curve; a longer one rises into the lane
                // above the pages (LANE), crosses there and comes down beside its page, so it never runs behind
                // the pages between.
                const curve = (from, to) => {
                    const a = position.get (from), b = position.get (to);
                    const y1 = a.y + NODE_H / 2, y2 = b.y + NODE_H / 2;
                    if (a.column === b.column) {
                        const x = a.x + NODE_W, bend = Math.min (GAP_X - 4, 10 + Math.abs (y2 - y1) * 0.05);
                        return 'M' + x + ' ' + y1 + 'C' + (x + bend) + ' ' + y1 + ',' + (x + bend) + ' ' + y2 + ',' + x + ' ' + y2;
                    }
                    const right = b.column > a.column;
                    const x1 = right ? a.x + NODE_W : a.x, x2 = right ? b.x : b.x + NODE_W;
                    if (Math.abs (b.column - a.column) === 1) {
                        const m = (x2 - x1) * 0.45;
                        return 'M' + x1 + ' ' + y1 + 'C' + (x1 + m) + ' ' + y1 + ',' + (x2 - m) + ' ' + y2 + ',' + x2 + ' ' + y2;
                    }
                    const d = right ? GAP_X / 2 : -GAP_X / 2, r = Math.min (8, Math.abs (d));
                    const g1 = x1 + d, g2 = x2 - d, s = right ? 1 : -1;
                    return 'M' + x1 + ' ' + y1 + 'H' + (g1 - s * r) + 'Q' + g1 + ' ' + y1 + ',' + g1 + ' ' + (y1 - r)
                        + 'V' + (LANE + r) + 'Q' + g1 + ' ' + LANE + ',' + (g1 + s * r) + ' ' + LANE
                        + 'H' + (g2 - s * r) + 'Q' + g2 + ' ' + LANE + ',' + g2 + ' ' + (LANE + r)
                        + 'V' + (y2 - r) + 'Q' + g2 + ' ' + y2 + ',' + (g2 + s * r) + ' ' + y2 + 'H' + x2;
                };
                list.forEach (page => page.links.forEach (target => {
                    if (position.has (target)) {
                        svg ('path', { class: 'pl-edge', d: curve (page.path, target), 'data-from': page.path, 'data-to': target }, edges);
                    }
                }));
            }
            nodes = new Map ();
            list.forEach (page => {
                const p = position.get (page.path);
                const count = into.get (page.path).length;
                const special = page.path === '' || page.path === '404.html';
                const node = svg ('g', {
                    class: 'pl-node ' + (inNav.has (page.path) ? 'nav' : special ? '' : strength (count))
                        + (special || out.get (page.path).length ? '' : ' dead'),
                    tabindex: '0', role: 'button', 'aria-pressed': String (page.path === selected), 'data-path': page.path,
                    'aria-label': special ? name (page.path) : name (page.path) + ': ' + format (count === 1 ? '{n} page links to it' : '{n} pages link to it', count)
                }, map);
                svg ('rect', { x: p.x, y: p.y, width: w, height: NODE_H, rx: 8 }, node);
                if (!special && !out.get (page.path).length) {
                    // a page that leads nowhere: a bar on its right side, where its links would leave
                    svg ('path', { class: 'pl-dead', d: 'M' + (p.x + w) + ' ' + (p.y + 10) + 'v' + (NODE_H - 20) }, node);
                }
                // the name on one line, or two when it is too long, the second shortened with an ellipsis
                // until it leaves room for the count (the title has the whole name)
                const room = w - (special ? 20 : 44);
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
                    svg ('text', { class: 'pl-count', x: p.x + w - 10, y: p.y + NODE_H / 2 + 5, 'text-anchor': 'end' }, node).textContent = count;
                }
                svg ('title', {}, node).textContent = name (page.path) + ' (/' + page.path + ')';
                nodes.set (page.path, node);
            });
            light (selected);
        };

        // Light one page's links: the pages that link to it (.from), the pages it links to (.to) and, on the
        // wide map, the curves between.
        const light = path => {
            map.classList.toggle ('lit', path !== null);
            const from = path === null ? [] : into.get (path);
            const to = path === null ? [] : out.get (path);
            nodes.forEach ((node, key) => {
                node.classList.toggle ('from', from.includes (key));
                node.classList.toggle ('to', to.includes (key));
                node.classList.toggle ('lit', key === path);
            });
            map.querySelectorAll ('.pl-edge').forEach (edge => {
                edge.classList.toggle ('in', edge.dataset.to === path);
                edge.classList.toggle ('out', edge.dataset.from === path);
            });
        };
        const chips = paths => {
            if (!paths.length) {
                return html ('p', { class: 'muted', text: t ('None.') });
            }
            const list = html ('ul', { class: 'pl-chips' });
            paths.forEach (path => list.append (html ('li', {}, html ('button', { type: 'button', class: 'chip', 'data-path': path, text: name (path) }))));
            return list;
        };
        // The picked page's details, under the map; on a phone they stay at the foot of the screen (.sheet)
        // while the map scrolls, with a button that closes them.
        const select = path => {
            selected = path === selected ? null : path;
            nodes.forEach ((node, key) => node.setAttribute ('aria-pressed', String (key === selected)));
            light (selected);
            const page = selected === null ? null : list.find (p => p.path === selected);
            detail.textContent = '';
            detail.classList.toggle ('picked', page !== null);
            if (!page) {
                detail.append (html ('p', { class: 'muted', text: t ('Point at a page on the map to see its links, or pick it to keep them.') }));
                return;
            }
            const from = into.get (selected);
            const to = out.get (selected).slice ().sort ((a, b) => name (a).localeCompare (name (b)));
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
                html ('button', { type: 'button', class: 'pl-close', 'data-close': '', 'aria-label': t ('Close'), text: '×' }),
                html ('div', {},
                    html ('h3', {}, html ('a', { href: '../' + selected, text: name (selected) })),
                    html ('p', { class: 'muted', text: facts.join (' · ') })),
                html ('div', {}, html ('h4', { text: format ('Linked from {n}', from.length) }), chips (from)),
                html ('div', {}, html ('h4', { text: format ('Links to {n}', to.length) }), chips (to)));
        };
        // Pick a page from elsewhere (a card of what to fix, a chip) and bring it into view: the whole map
        // on a wide screen, the page itself on a phone, above the details at the foot of the screen.
        const pick = path => {
            selected = null;
            select (path);
            const node = nodes.get (path);
            if (node) {
                node.focus ({ preventScroll: true });
                if (map.classList.contains ('narrow')) {
                    window.scrollTo ({ top: Math.max (0, node.getBoundingClientRect ().top + window.scrollY - 140) });
                } else {
                    document.querySelector ('.pl-legend').scrollIntoView ({ block: 'start' });
                }
            }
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
        // pointing at (or tabbing to) a page shows its links until the pointer leaves; a picked page's stay
        const peek = event => {
            const node = event.target.closest && event.target.closest ('.pl-node');
            if (node && selected === null) {
                light (node.dataset.path);
            }
        };
        const unpeek = event => {
            const node = event.target.closest && event.target.closest ('.pl-node');
            if (node && selected === null) {
                light (null);
            }
        };
        map.addEventListener ('pointerover', peek);
        map.addEventListener ('pointerout', unpeek);
        map.addEventListener ('focusin', peek);
        map.addEventListener ('focusout', unpeek);
        detail.addEventListener ('click', event => {
            if (event.target.closest ('[data-close]')) {
                const node = nodes.get (selected);
                select (selected);
                // back to the page from the keyboard; a tap leaves nothing focused, which would light it again
                if (node && event.detail === 0) {
                    node.focus ({ preventScroll: true });
                }
                return;
            }
            const chip = event.target.closest ('button[data-path]');
            if (chip) {
                pick (chip.dataset.path);
            }
        });
        render ();
        select (null);
        let waiting = 0;
        window.addEventListener ('resize', () => {
            clearTimeout (waiting);
            waiting = setTimeout (render, 150);
        });
        return { pick: pick };
    }

    function fillTable (site, counted) {
        const { nav, name, into, out, clicks, inNav } = site;
        const rows = document.getElementById ('pl-rows');
        rows.textContent = '';
        const ordered = counted.slice ().sort ((a, b) => (inNav.has (a.path) - inNav.has (b.path))
            || (into.get (a.path).length - into.get (b.path).length)
            || ((clicks.has (b.path) ? clicks.get (b.path) : 99) - (clicks.has (a.path) ? clicks.get (a.path) : 99))
            || name (a.path).localeCompare (name (b.path)));
        const cell = (label, attrs, ...children) => html ('td', Object.assign ({ 'data-label': t (label) }, attrs), ...children);
        ordered.forEach (page => {
            const from = into.get (page.path);
            const onward = out.get (page.path).length;
            const header = inNav.has (page.path);
            const sources = from.map (name).join (', ');
            rows.append (html ('tr', {},
                cell ('Page', { class: 'cell-script' }, html ('a', { href: '../' + page.path, text: name (page.path) })),
                cell ('Section', {}, sectionName (page, nav)),
                cell ('Linked from', { class: 'num ' + (header ? '' : strength (from.length)) }, String (from.length)),
                cell ('The pages that link to it', {}, header ? (sources ? sources + ' ' : '') : sources,
                    header ? html ('span', { class: 'muted', text: t ('(and the header of every page)') })
                        : from.length ? '' : html ('span', { class: 'muted', text: t ('None, only the footer') })),
                cell ('Links to', { class: 'num ' + (onward ? '' : 'none') }, String (onward))));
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
