// Search in a ddc3 corpus from the browser (ddc3/doc/ddc_protocol.md, command run_query, format=json).
// nginx proxies only /ddc-daemon/run_query to the ddc server (GET, limit <= 99), see the nginx config of aot.ru.
// The page url keeps the query and the first hit: search_ddc.html?q=QUERY&start=N

const DdcUrl = '/ddc-daemon/run_query';
// the corpora of the checkboxes: the leaves of the ddc root server (ddc_server.cfg on the ddc host); a query to a
// part of them gets the subcorpus directive " :leaf1,leaf2..." (ddc3/doc/ddc_query.md, Subcorpus Paths)
const Corpora = {
    flibusta: ['flibusta01', 'flibusta02', 'flibusta03', 'flibusta04',
               'flibusta05', 'flibusta06', 'flibusta07', 'flibusta08'],
    ruwiki: ['wiki1', 'wiki2', 'wiki3', 'wiki4'],
};
const HitsPerPage = 10;
// seconds for a query (the ddc default is 10): a frequent morphological pattern ("[С од,ед,мр] Путин") takes
// ~9 s on all the Flibusta leaves, a far page twice as long
const TimeOut = 40;
const NoSpaceBefore = new Set(['.', ',', ';', ':', '!', '?', ')', '»']);

function appendText(parent, text) {
    parent.appendChild(document.createTextNode(text));
}

// tokens: strings (the context around the hit sentence) or [match_id, word, ...]
function appendTokens(parent, tokens) {
    let first = true, prevHit = false;
    for (const t of tokens) {
        const [isHit, word] = Array.isArray(t) ? [t[0], t[1]] : [0, t];
        if (!word) continue;
        if (!first && !NoSpaceBefore.has(word[0]))
            appendText(parent, prevHit && isHit ? ' ' : ' ');
        if (isHit) {
            const b = document.createElement('b');
            b.textContent = word;
            parent.appendChild(b);
        } else {
            appendText(parent, word);
        }
        first = false;
        prevHit = isHit;
    }
}

// bibl: "Author. Title" (a free Bibl field of flibusta.opt, needs OutputBibliographyOfHits 1)
function hitTitle(meta) {
    let s = meta.bibl || meta.orig_ || (meta.file_ || '').split('/').pop();
    const date = meta.date_ || '';
    if (date && !date.startsWith('0000'))
        s += ' (' + date.substring(0, 4) + ')';
    return s;
}

function selectedCorpora() {
    return Object.keys(Corpora).filter(c => document.getElementById('corpus_' + c).checked);
}

function setCorpora(names) {
    for (const c of Object.keys(Corpora))
        document.getElementById('corpus_' + c).checked = names.includes(c);
}

// the query sent to ddc: with " :leaves" if not all the corpora are selected and the query has no such directive
function ddcQuery(query) {
    const sel = selectedCorpora();
    if (sel.length === 0 || sel.length === Object.keys(Corpora).length || /\s:[^\s"]+\s*$/.test(query))
        return query;
    return query + ' :' + sel.flatMap(c => Corpora[c]).join(',');
}

function pageUrl(query, start) {
    return 'search_ddc.html?' + new URLSearchParams({q: query, start: start, c: selectedCorpora().join(',')});
}

function showMessage(holder, text) {
    holder.replaceChildren();
    const p = document.createElement('p');
    p.textContent = text;
    holder.appendChild(p);
}

function showResult(holder, query, start, answer) {
    holder.replaceChildren();
    const nhits = answer.nhits_.toLocaleString('ru-RU');
    const head = document.createElement('p');
    head.textContent = 'Предложения ' + (start + 1) + '-' + answer.end_ + ' из '
        + (answer.nhits_estimated_ ? 'примерно ' : '') + nhits;
    holder.appendChild(head);
    for (const hit of answer.hits_) {
        const h4 = document.createElement('h4');
        h4.textContent = hitTitle(hit.meta_ || {});
        holder.appendChild(h4);
        const p = document.createElement('p');
        hit.ctx_.forEach((part, i) => {
            if (i > 0) appendText(p, ' ');
            appendTokens(p, part);
        });
        holder.appendChild(p);
    }
    if (answer.end_ < answer.nhits_ && answer.hits_.length > 0) {
        const a = document.createElement('a');
        a.href = pageUrl(query, answer.end_);
        a.textContent = 'дальше';
        a.addEventListener('click', (e) => {
            e.preventDefault();
            history.pushState(null, '', a.href);
            search(query, answer.end_);
        });
        holder.appendChild(a);
    }
}

// count(...) #by[...]: the answer has counts_ ([count, key, ...] rows) instead of hits_
const CountPageSize = 99;    // the limit of the nginx proxy
const CountMaxRows = 2000;
const MinYear = 1700, MaxYear = new Date().getFullYear();

function isCountQuery(query) {
    return /^\s*count\s*\(/i.test(query);
}

async function fetchAnswer(query, start, limit) {
    const params = new URLSearchParams({query: ddcQuery(query), format: 'json', start: start, limit: limit,
                                        timeout: TimeOut});
    const response = await fetch(DdcUrl + '?' + params);
    if (!response.ok)
        throw new Error('http status ' + response.status);
    const answer = await response.json();
    if (answer.nstatus_ || answer.istatus_ || answer.error_)
        throw new Error(answer.error_ || ('ddc status ' + answer.nstatus_ + '/' + answer.istatus_));
    return answer;
}

// all the rows of a count query, by pages of CountPageSize
async function fetchCounts(query) {
    let rows = [], start = 0;
    while (rows.length < CountMaxRows) {
        const answer = await fetchAnswer(query, start, CountPageSize);
        const page = answer.counts_ || [];
        rows = rows.concat(page);
        start += page.length;
        if (page.length === 0 || start >= answer.nhits_)
            break;
    }
    return rows;
}

// a histogram of the counts by year (the keys of #by[date/1] or #by[date/10]); other keys: null
function yearHistogram(rows) {
    const years = rows.map(r => [parseInt(r[1], 10), r[0]])
        .filter(([y]) => /^\d{4}$/.test(String(y)) && y >= MinYear && y <= MaxYear);
    if (years.length < 2)
        return null;
    years.sort((a, b) => a[0] - b[0]);
    const maxCount = Math.max(...years.map(y => y[1]));
    const W = 900, H = 260, left = 60, bottom = 30, top = 10;
    const stepYears = years.every(([y]) => y % 10 === 0) ? 10 : 1;   // #by[date/10]: decades
    const span = years[years.length - 1][0] - years[0][0] + stepYears;
    const bw = (W - left - 10) / span;
    const ns = 'http://www.w3.org/2000/svg';
    const svg = document.createElementNS(ns, 'svg');
    svg.setAttribute('viewBox', `0 0 ${W} ${H}`);
    svg.setAttribute('width', '100%');
    svg.style.maxWidth = W + 'px';
    const add = (tag, attrs, text) => {
        const el = document.createElementNS(ns, tag);
        for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, v);
        if (text !== undefined) el.textContent = text;
        svg.appendChild(el);
        return el;
    };
    for (const [y, c] of years) {
        const h = (H - bottom - top) * c / maxCount;
        const bar = add('rect', {x: left + (y - years[0][0]) * bw, y: H - bottom - h,
                                 width: Math.max(bw * stepYears - 1, 1), height: h, fill: '#4a78b0'});
        const title = document.createElementNS(ns, 'title');
        title.textContent = y + ': ' + c.toLocaleString('ru-RU');
        bar.appendChild(title);
    }
    add('line', {x1: left, y1: H - bottom, x2: W - 10, y2: H - bottom, stroke: '#888'});
    add('text', {x: left - 5, y: top + 10, 'text-anchor': 'end', 'font-size': 12}, maxCount.toLocaleString('ru-RU'));
    add('text', {x: left - 5, y: H - bottom, 'text-anchor': 'end', 'font-size': 12}, '0');
    const step = span > 200 ? 50 : span > 60 ? 20 : span > 20 ? 10 : 1;
    for (let y = Math.ceil(years[0][0] / step) * step; y <= years[years.length - 1][0]; y += step)
        add('text', {x: left + (y - years[0][0] + stepYears / 2) * bw, y: H - bottom + 16, 'text-anchor': 'middle',
                     'font-size': 12}, String(y));
    return svg;
}

function showCounts(holder, rows) {
    holder.replaceChildren();
    const total = rows.reduce((s, r) => s + r[0], 0);
    const head = document.createElement('p');
    head.textContent = 'Всего ' + total.toLocaleString('ru-RU') + ', строк ' + rows.length.toLocaleString('ru-RU')
        + (rows.length >= CountMaxRows ? ' (показаны первые ' + CountMaxRows + ')' : '');
    holder.appendChild(head);
    const svg = yearHistogram(rows);
    if (svg) {
        const note = document.createElement('p');
        note.textContent = 'По годам ' + MinYear + '–' + MaxYear + ' (книги без года не показаны):';
        holder.appendChild(note);
        holder.appendChild(svg);
    }
    const table = document.createElement('table');
    const sorted = svg ? [...rows].sort((a, b) => (parseInt(a[1], 10) || 0) - (parseInt(b[1], 10) || 0))
                       : [...rows].sort((a, b) => b[0] - a[0]);
    for (const r of sorted) {
        const tr = document.createElement('tr');
        for (const v of [r.slice(1).join(' '), r[0].toLocaleString('ru-RU')]) {
            const td = document.createElement('td');
            td.textContent = v;
            tr.appendChild(td);
        }
        table.appendChild(tr);
    }
    holder.appendChild(table);
}

async function search(query, start) {
    const holder = document.getElementById('ddc_result');
    document.getElementById('search_text').value = query;
    if (!query) {
        holder.replaceChildren();
        return;
    }
    showMessage(holder, isCountQuery(query) ? 'Считаем...' : 'Ищем...');
    try {
        if (isCountQuery(query)) {
            showCounts(holder, await fetchCounts(query));
        } else {
            showResult(holder, query, start, await fetchAnswer(query, start, HitsPerPage));
        }
        window.scrollTo(0, 0);
    } catch (e) {
        showMessage(holder, 'Ошибка: ' + e.message);
    }
}

function searchFromUrl() {
    const params = new URLSearchParams(window.location.search);
    const start = Math.max(0, parseInt(params.get('start') || '0', 10) || 0);
    if (params.has('c'))
        setCorpora(params.get('c').split(','));
    search((params.get('q') || '').trim(), start);
}

document.getElementById('search_form').addEventListener('submit', (e) => {
    e.preventDefault();
    const query = document.getElementById('search_text').value.trim();
    history.pushState(null, '', pageUrl(query, 0));
    search(query, 0);
});
for (const c of Object.keys(Corpora)) {
    document.getElementById('corpus_' + c).addEventListener('change', () => {
        const query = document.getElementById('search_text').value.trim();
        history.pushState(null, '', pageUrl(query, 0));
        search(query, 0);
    });
}
window.addEventListener('popstate', searchFromUrl);
searchFromUrl();
