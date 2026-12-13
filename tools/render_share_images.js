// Draws the link preview images of the site (og:image): docs/assets/share/<name>.png, 1200 x 630.
//
// Each card is a drawing of one page (the figure CARDS names) on the page's own light background,
// with the Tapir mark and name above it and the site's address: no sentence, so one image serves the
// page in every language (the title and description of a preview come from the page itself). A page
// without a card of its own uses default.png, the home page's floor plan.
//
// Run it by hand when a drawing on CARDS changes: it needs Node.js and Playwright with its Chromium
// (npm install playwright, npx playwright install chromium), and serves docs/ itself.
//
//   node tools/render_share_images.js [name ...]
//
// A page points to its card in its head, after og:url (see branding/WEBSITE_STYLE.md, "Link previews"):
//   <meta property="og:image" content="https://archicad-api.com/assets/share/<name>.png">
//   <meta property="og:image:width" content="1200">
//   <meta property="og:image:height" content="630">
//   <meta property="og:image:alt" data-i18n-attrs="content" content="Tapir: Automation for Archicad">
//   <meta name="twitter:card" content="summary_large_image">

const http = require ('http');
const fs = require ('fs');
const path = require ('path');
const { chromium } = require ('playwright');

const DOCS = path.join (__dirname, '..', 'docs');
const OUT = path.join (DOCS, 'assets', 'share');

// name: [page, the figure drawn, options]; options: index (which of the page's matches, 0 when
// left out), scale (the largest enlargement, 2.2 when left out), style (CSS added to the copy,
// e.g. to lay a figure out on one row or cut a long table after its first rows) and click (what to
// click first, e.g. a page of Pager's map, whose links show only once it is picked).
const CARDS = {
    'default': ['', '#plan'],
    'about': ['about/', 'table'],
    'api-coverage': ['api-coverage/', '.tiles'],
    'archicad-addon': ['archicad-addon/', 'pre'],
    'community': ['community/', 'figure.growth'],
    'docs': ['docs/', '.ways'],
    'downloads': ['downloads/', 'figure.dl-chart-figure'],
    'field-coverage': ['field-coverage/', '.tiles'],
    'gh-coverage': ['gh-coverage/', '.tiles'],
    'limits': ['limits/', 'table', { style: 'width:1000px;max-width:none;display:block;height:228px;overflow:hidden' }],
    'macros': ['scripts/', 'figure.ui-ba', { index: 0, scale: 4, style: 'display:flex;align-items:center;gap:20px;width:max-content;max-width:none' }],
    'roadmap': ['roadmap/', '.ui-frame', { index: 3 }],
    'scripts': ['scripts/', 'figure.ui-ba', { index: 1, scale: 4, style: 'display:flex;align-items:center;gap:20px;width:max-content;max-width:none' }],
    'share-a-script': ['scripts/share/', '.ui-frame'],
    'start': ['start/', '.ui-frame'],
    'help': ['help/', '.ui-frame'],
    'test': ['test/', '.ui-frame'],
    'tutorials': ['tutorials/', '.ui-draw', { index: 2 }],
    'ai': ['ai/', 'main .two'],
    'mcp': ['mcp/', 'figure.ui-chat'],
    'grasshopper': ['grasshopper/', 'main div.ui-frame'],
    'how-it-works': ['how-it-works/', '.map'],
    'batch-rename-views': ['tutorials/batch-rename-views/', 'figure.ui-result > .ui-frame'],
    'connect-grasshopper-to-archicad': ['tutorials/connect-grasshopper-to-archicad/', 'figure.ui-result > .ui-frame'],
    'export-properties-to-excel': ['tutorials/export-properties-to-excel/', 'figure.ui-result > .ui-frame'],
    'first-python-script': ['tutorials/first-python-script/', 'figure.ui-result > .ui-frame'],
    'number-doors-and-windows-by-zone': ['tutorials/number-doors-and-windows-by-zone/', 'figure.ui-result > .ui-frame'],
    'pager': ['pager/', '.pl-map-wrap', { click: '.pl-node[data-path="start/"]' }]
};

const TYPES = { '.html': 'text/html', '.css': 'text/css', '.js': 'text/javascript', '.svg': 'image/svg+xml',
                '.png': 'image/png', '.json': 'application/json', '.ico': 'image/x-icon', '.woff2': 'font/woff2' };

function serve () {
    const server = http.createServer ((request, response) => {
        let file = path.join (DOCS, decodeURIComponent (new URL (request.url, 'http://x').pathname));
        if (!file.startsWith (DOCS)) {
            response.writeHead (403).end ();
            return;
        }
        if (fs.existsSync (file) && fs.statSync (file).isDirectory ()) {
            file = path.join (file, 'index.html');
        }
        fs.readFile (file, (error, data) => {
            if (error) {
                response.writeHead (404).end ();
                return;
            }
            response.writeHead (200, { 'Content-Type': TYPES[path.extname (file)] || 'application/octet-stream' }).end (data);
        });
    });
    return new Promise (resolve => server.listen (0, '127.0.0.1', () => resolve (server)));
}

async function main () {
    const wanted = process.argv.slice (2);
    const names = wanted.length ? wanted : Object.keys (CARDS);
    for (const name of names) {
        if (!CARDS[name]) {
            throw new Error ('No card named ' + name + '; the cards: ' + Object.keys (CARDS).join (', '));
        }
    }
    fs.mkdirSync (OUT, { recursive: true });
    const server = await serve ();
    const base = 'http://127.0.0.1:' + server.address ().port + '/';
    const browser = await chromium.launch ();
    // The light mode and full motion off, as the card is a still; the web fonts load as on the site.
    const context = await browser.newContext ({ viewport: { width: 1200, height: 630 }, deviceScaleFactor: 1, colorScheme: 'light' });
    await context.addInitScript (() => localStorage.setItem ('tapir-display', JSON.stringify ({ theme: 'light' })));
    const page = await context.newPage ();
    for (const name of names) {
        const [address, selector, options] = CARDS[name];
        await page.goto (base + address + '?nomotion', { waitUntil: 'networkidle' });
        await page.evaluate (() => document.fonts.ready);
        if (options && options.click) {
            await page.click (options.click);
            await page.waitForTimeout (300);
        }
        const found = await page.evaluate (([selector, options]) => {
            const figure = document.querySelectorAll (selector)[options.index || 0];
            if (!figure) {
                return false;
            }
            const width = figure.getBoundingClientRect ().width;
            const head = document.querySelector ('.hero, .page-head') || document.body;
            const card = document.createElement ('div');
            card.style.cssText = 'position:fixed;inset:0;width:1200px;height:630px;z-index:2147483647;display:flex;' +
                'flex-direction:column;box-sizing:border-box;padding:40px 56px 44px;gap:28px;overflow:hidden;' +
                'background:' + getComputedStyle (head).backgroundColor;
            const top = document.createElement ('div');
            top.style.cssText = 'display:flex;align-items:center;justify-content:space-between;flex:none';
            const brand = document.querySelector ('.site-header .brand').cloneNode (true);
            brand.removeAttribute ('href');
            brand.style.cssText = 'font-size:40px;gap:16px;text-decoration:none';
            // The moss mark, which the light header shows; the cream one is for dark backgrounds.
            brand.querySelectorAll ('img:not(.brand-tile)').forEach (img => img.remove ());
            brand.querySelectorAll ('img').forEach (img => { img.style.cssText = 'display:block;width:48px;height:48px'; });
            const site = document.createElement ('span');
            site.textContent = 'archicad-api.com';
            site.style.cssText = 'font:500 26px var(--mono);color:var(--muted)';
            top.append (brand, site);
            const stage = document.createElement ('div');
            stage.style.cssText = 'flex:1;min-height:0;display:flex;align-items:center;justify-content:center;position:relative';
            const copy = figure.cloneNode (true);
            // Only the drawing: its caption is a sentence in English.
            copy.querySelectorAll ('figcaption').forEach (caption => caption.remove ());
            // As wide as its drawing (a frame fills the page's column), at most as on the page.
            copy.style.width = 'fit-content';
            copy.style.maxWidth = width + 'px';
            copy.style.margin = '0';
            copy.style.flex = 'none';
            if (options.style) {
                copy.style.cssText += ';' + options.style;
            }
            stage.append (copy);
            card.append (top, stage);
            document.body.append (card);
            const room = stage.getBoundingClientRect ();
            const box = copy.getBoundingClientRect ();
            const scale = Math.min (options.scale || 2.2, room.width / box.width, room.height / box.height);
            copy.style.transform = 'scale(' + scale + ')';
            window.scrollTo (0, 0);
            return true;
        }, [selector, options || {}]);
        if (!found) {
            throw new Error (name + ': no ' + selector + ' on /' + address);
        }
        await page.waitForTimeout (300);
        await page.screenshot ({ path: path.join (OUT, name + '.png'), clip: { x: 0, y: 0, width: 1200, height: 630 } });
        console.log ('docs/assets/share/' + name + '.png');
    }
    await browser.close ();
    server.close ();
}

main ().catch (error => {
    console.error (error.message);
    process.exit (1);
});
