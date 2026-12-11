/* SPDX-License-Identifier: GPL-3.0-only */
/* BLN-1's "Ask the manual": a search with no server, on the manual page and the guide page.
 * The index (manual/search.json, tools/make_guide.py) holds the guide's tasks, every block of the manual (a paragraph,
 * a list item or a table row, with its id) and the cheat sheets' text; its paths are from the site's root.
 * A form.ask[data-index] and a #ask-out on the page turn it on; ?q= in the address asks at once. */
{
  const form = document.querySelector("form.ask[data-index]");
  const out = document.getElementById("ask-out");
  if (form && out) {
    const input = form.querySelector("input");
    const indexUrl = new URL(form.dataset.index, location.href);
    const root = new URL("../", indexUrl);
    const STOP = new Set(("a an and are as at be by can change could do does for from get go how i if in into is it its make me my " +
      "of on or should so the then there this to up want way what when where which who why will with would you your").split(" "));
    let data = null, loading = null, docs = [], df = new Map();

    const esc = s => String(s).replace(/[&<>"']/g, c => "&#" + c.charCodeAt(0) + ";");
    const stem = w => {
      w = w.replace(/'s$/, "").replace(/'/g, "");
      if (w.length > 4 && w.endsWith("ies")) w = w.slice(0, -3) + "y";
      else if (w.length > 3 && w.endsWith("s") && !w.endsWith("ss")) w = w.slice(0, -1);
      if (w.length > 5 && w.endsWith("ing")) w = w.slice(0, -3);
      else if (w.length > 4 && w.endsWith("ed")) w = w.slice(0, -2);
      if (w.length > 4 && w.endsWith("e")) w = w.slice(0, -1);
      return w;
    };
    const words = t => (t.toLowerCase().replace(/[’‘]/g, "'").match(/[a-z0-9#+'-]+/g) || [])
      .map(w => w.replace(/^[-']+|[-']+$/g, "")).filter(Boolean);
    const toks = t => new Set(words(t).map(stem));

    function prepare(d) {
      data = d;
      const add = (kind, item, fields) => {
        const f = fields.map(([text, w]) => [toks(text), w]);
        const all = new Set();
        f.forEach(([s]) => s.forEach(x => all.add(x)));
        all.forEach(x => df.set(x, (df.get(x) || 0) + 1));
        docs.push({ kind, item, f });
      };
      d.tasks.forEach(t => add("task", t, [[t.title, 3], [t.words, 2], [t.steps.join(" "), 0.6]]));
      d.manual.forEach(b => add("manual", b, [[b[2], 1.2], [b[3], 1]]));
      d.sheets.forEach(s => add("sheet", s, [[s[1], 1.5], [s[2], 0.6]]));
    }
    function load() {
      if (!loading) loading = fetch(indexUrl).then(r => r.ok ? r.json() : Promise.reject(r.status)).then(prepare);
      return loading;
    }
    function terms(q) {
      // a word weighs as rare as it is; a word it stands for (BPM: tempo) at most 0.6 of the word's own weight
      const idf = t => Math.log(1 + docs.length / (df.get(t) || docs.length));
      const seen = new Map();
      words(q).filter(w => !STOP.has(w)).forEach(w => {
        const s = stem(w), own = Math.max(idf(s), 1);
        seen.set(s, Math.max(seen.get(s) || 0, idf(s)));
        (data.syn[w] || data.syn[s] || []).forEach(x => {
          const y = stem(x);
          seen.set(y, Math.max(seen.get(y) || 0, 0.6 * Math.min(idf(y), own)));
        });
      });
      return [...seen].map(([t, w]) => ({ t, w }));
    }
    const score = (doc, ts) => ts.reduce((n, { t, w }) => {
      let best = 0;
      doc.f.forEach(([s, fw]) => { if (s.has(t) && fw > best) best = fw; });
      return n + w * best;
    }, 0);
    function snippet(text, ts) {
      const want = new Set(ts.map(x => x.t));
      const parts = text.split(/(?<=[.;:!?])\s+/);
      let i = parts.findIndex(p => words(p).some(w => want.has(stem(w))));
      if (i < 0) i = 0;
      let s = parts[i];
      if (s.length < 90 && parts[i + 1]) s += " " + parts[i + 1];
      if (s.length > 260) s = s.slice(0, 257).replace(/\s\S*$/, "") + "…";
      return esc(s).replace(/[A-Za-z0-9#+'-]+/g, w => want.has(stem(w.toLowerCase())) ? "<mark>" + w + "</mark>" : w);
    }
    const href = p => new URL(p, root).href;
    function answer(t) {
      return `<article class="answer"><div class="txt"><p class="kind">${esc(t.cat)}</p><h3>${esc(t.title)}</h3>` +
        `<ol class="steps">${t.steps.map(s => `<li>${esc(s)}</li>`).join("")}</ol><p class="more">` +
        `<a href="${href(t.manual[0])}">Manual: ${esc(t.manual[1])}</a> · <a href="${href(t.sheet[0])}">Sheet: ${esc(t.sheet[1])}</a>` +
        ` · <a href="${href("guide/#" + t.id)}">In the guide</a></p></div>` +
        `<img src="${href(t.img)}" alt="${esc(t.alt)}" width="1000" height="720"></article>`;
    }
    function ask(q) {
      const ts = terms(q);
      if (!ts.length) { out.innerHTML = ""; return; }
      const total = ts.reduce((n, x) => n + x.w, 0);
      const ranked = docs.map(d => ({ d, s: score(d, ts) })).filter(x => x.s > 0).sort((a, b) => b.s - a.s);
      const tasks = ranked.filter(x => x.d.kind === "task").slice(0, 4);
      const per = new Map();
      const man = ranked.filter(x => x.d.kind === "manual").filter(x => {
        const h = x.d.item[1], n = per.get(h) || 0;
        per.set(h, n + 1);
        return n < 2;
      }).slice(0, 6);
      const sh = ranked.filter(x => x.d.kind === "sheet").slice(0, 3);
      let h = "";
      const top = tasks[0];
      if (top && top.s >= 1.2 * total) {
        h += answer(top.d.item);
        tasks.shift();
      }
      if (tasks.length) h += `<h4>${top && h ? "Also" : "Tasks"}</h4><div class="tasks">` + tasks.map(x =>
        `<a class="hit" href="${href("guide/#" + x.d.item.id)}" data-task="${esc(x.d.item.id)}"><b>${esc(x.d.item.title)}</b>` +
        `<span>${esc(x.d.item.steps[0])}</span></a>`).join("") + "</div>";
      h += `<div class="cols"><div><h4>In the manual</h4>` + (man.length ? man.map(x =>
        `<a class="hit" href="${href("manual/#" + x.d.item[0])}"><b>${esc(x.d.item[2])}</b><span>${snippet(x.d.item[3], ts)}</span></a>`).join("")
        : `<p class="small">Nothing in the manual. Try other words, or browse <a href="${href("guide/")}">the guide</a>.</p>`) + "</div>";
      h += `<div><h4>On the cheat sheets</h4>` + (sh.length ? sh.map(x =>
        `<a class="hit" href="${href("cheatsheets/" + x.d.item[0] + ".html")}"><b>${esc(x.d.item[1])}</b><span>${snippet(x.d.item[2], ts)}</span></a>`).join("")
        : `<p class="small">No sheet.</p>`) + "</div></div>";
      out.innerHTML = h;
    }
    const run = () => {
      const q = input.value.trim();
      if (!q) { out.innerHTML = ""; return; }
      load().then(() => ask(q)).catch(() => { out.innerHTML = '<p class="small">The search could not load its index.</p>'; });
    };
    let timer = 0;
    form.addEventListener("submit", e => { e.preventDefault(); run(); });
    input.addEventListener("input", () => { clearTimeout(timer); timer = setTimeout(run, 220); });
    input.addEventListener("focus", () => { load().catch(() => {}); }, { once: true });
    out.addEventListener("click", e => {          // a task on this page (the guide): there, not a reload
      const a = e.target.closest("a[data-task]");
      const card = a && document.getElementById(a.dataset.task);
      if (card) { e.preventDefault(); input.value = ""; out.innerHTML = answer(data.tasks.find(t => t.id === a.dataset.task)); }
    });
    const q = new URLSearchParams(location.search).get("q");
    if (q) { input.value = q; run(); }
  }
}
