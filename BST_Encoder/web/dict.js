// Smart Dictionary & Intelligent Word Analysis UI (all logic in C++ backend)
(() => {
  const esc = s => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
  const dlText = (filename, content, mime = 'text/plain;charset=utf-8') => {
    const url = URL.createObjectURL(new Blob([content], { type: mime }));
    const a = document.createElement('a');
    a.href = url; a.download = filename;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    toast(`Downloaded ${filename}`, true);
  };

  const CATEGORIES = ['Programming', 'Computer Science', 'Mathematics', 'Science', 'General English'];
  const catOptions = (includeAll = false) =>
    (includeAll ? '<option value="">All categories</option>' : '') +
    CATEGORIES.map(c => `<option value="${esc(c)}">${esc(c)}</option>`).join('');

  const DICT_PAGES = [
    ['dict-dashboard', 'Dictionary Dashboard', 'Overview of dictionary BST state, favorites, and recent activity.'],
    ['dict-add',       'Add New Word',         'Insert words into the dictionary BST (recursive or iterative).'],
    ['dict-search',    'Search Dictionary',    'Exact search with comparisons, rank, predecessor/successor, LCA, kth, and range queries.'],
    ['dict-affix',     'Prefix & Suffix Search', 'Find words by prefix, suffix, character length, or category.'],
    ['dict-suggest',   'Smart Suggestions',    'Find closest words using Levenshtein edit distance.'],
    ['dict-explorer',  'Dictionary Explorer',  'Browse, traverse, edit, favorite, or delete dictionary words.'],
    ['dict-tree',      'BST Visualization',    'Interactive zoomable dictionary BST with animated search, insert, and delete.'],
    ['dict-analytics', 'BST Analytics',        'Tree depth metrics and sorted vs reverse vs random insertion experiments.'],
    ['dict-avl',       'AVL vs BST Comparison','Compare the dictionary BST against a self-balancing AVL tree.'],
    ['dict-io',        'Dictionary Import & Export', 'Import .txt/.csv word lists and export filtered results.'],
    ['dict-doc',       'Document Vocabulary Analysis', 'Analyze .txt documents for word frequencies, categories, and unknown words.'],
    ['dict-history',   'Search History',       'Review recent searches, comparisons, additions, and favorites.'],
    ['dict-backup',    'Settings & Backup',    'Load sample data, create full backups, restore, or reset the dictionary.']
  ];

  // Register sidebar section & pages
  const nav = $('nav');
  const grp = document.createElement('div');
  grp.className = 'nav-group';
  grp.textContent = 'Smart Dictionary';
  nav.appendChild(grp);

  const main = document.querySelector('main');
  const sections = {};
  DICT_PAGES.forEach(([id, title, sub]) => {
    PAGES[id] = [title, sub];
    const a = document.createElement('a');
    a.href = '#' + id;
    a.dataset.page = id;
    a.textContent = title;
    if (id === 'dict-dashboard') {
      const pill = document.createElement('span');
      pill.className = 'pill'; pill.id = 'dictNavCount'; pill.textContent = '0';
      a.appendChild(pill);
    }
    nav.appendChild(a);

    const sec = document.createElement('section');
    sec.className = 'page';
    sec.id = 'page-' + id;
    sec.hidden = true;
    main.appendChild(sec);
    sections[id] = sec;
  });

  // Shared state refreshers
  let dictState = null;
  async function refreshDictState() {
    const r = await api('/api/dict/state');
    if (r.ok) {
      dictState = r;
      const badge = $('dictNavCount');
      if (badge) badge.textContent = r.count;
    }
    return r;
  }

  function renderEntriesTable(container, entries, opts = {}) {
    if (!entries || !entries.length) {
      container.innerHTML = '<div class="empty">No matching words found.</div>';
      return;
    }
    const tbl = document.createElement('table');
    tbl.innerHTML = `<thead><tr><th>Word</th><th>Category</th><th>Meaning</th><th>Example</th>${opts.actions ? '<th>Actions</th>' : ''}</tr></thead>`;
    const tb = document.createElement('tbody');
    entries.forEach(e => {
      const tr = document.createElement('tr');
      tr.innerHTML =
        `<td><b>${esc(e.word)}</b> ${e.favorite ? '<span title="Favorite" style="color:var(--warn)">★</span>' : ''}</td>` +
        `<td><span class="cat-pill">${esc(e.category)}</span></td>` +
        `<td style="font-family:inherit;white-space:normal;min-width:180px">${esc(e.meaning)}</td>` +
        `<td style="font-family:inherit;white-space:normal;color:var(--muted)">${esc(e.example || '–')}</td>`;
      if (opts.actions) {
        const td = document.createElement('td');
        td.style.whiteSpace = 'nowrap';
        const favBtn = document.createElement('button');
        favBtn.className = 'btn small ghost'; favBtn.type = 'button';
        favBtn.textContent = e.favorite ? '★' : '☆';
        favBtn.title = 'Toggle favorite';
        favBtn.onclick = async () => {
          const r = await api('/api/dict/favorite', { word: e.word });
          toast(r.message, r.ok);
          if (opts.onChange) opts.onChange();
        };
        const editBtn = document.createElement('button');
        editBtn.className = 'btn small'; editBtn.type = 'button'; editBtn.textContent = 'Edit';
        editBtn.onclick = () => opts.onEdit && opts.onEdit(e);
        const delBtn = document.createElement('button');
        delBtn.className = 'btn small danger'; delBtn.type = 'button'; delBtn.textContent = 'Delete';
        delBtn.onclick = async () => {
          if (!confirm(`Delete "${e.word}" from dictionary?`)) return;
          const r = await api('/api/dict/delete', { word: e.word });
          toast(r.message, r.ok);
          if (opts.onChange) opts.onChange();
        };
        td.append(favBtn, ' ', editBtn, ' ', delBtn);
        tr.appendChild(td);
      }
      tb.appendChild(tr);
    });
    tbl.appendChild(tb);
    container.textContent = '';
    container.appendChild(tbl);
  }

  // ================= 1. Dashboard =================
  sections['dict-dashboard'].innerHTML = `
    <div class="banner" id="dictEmptyBanner" hidden>
      <div><b>Dictionary is empty.</b><br><span style="color:var(--muted)">Load the built-in 36-word sample dictionary or add your own words.</span></div>
      <button class="btn primary" id="dSampleBtn" type="button">Load Sample Dictionary</button>
      <a class="btn" href="#dict-add" style="text-decoration:none">Add Word</a>
    </div>
    <div class="kpi-grid" id="dKpis"></div>
    <div class="grid">
      <div class="card"><h2>Categories</h2><div id="dCats" class="chips"></div></div>
      <div class="card"><h2>Favorite Words</h2><div id="dFavs" class="chips"></div></div>
    </div>
    <div class="grid">
      <div class="card"><h2>Recently Added</h2><div id="dRecAdd" class="chips"></div></div>
      <div class="card"><h2>Recently Searched</h2><div id="dRecSearch" class="chips"></div></div>
    </div>`;

  async function loadDashboard() {
    const r = await refreshDictState();
    if (!r.ok) return;
    $('dictEmptyBanner').hidden = r.count > 0;
    const kpis = [
      ['Total Words', r.count],
      ['BST Height', r.height],
      ['Leaf Nodes', r.leafNodes],
      ['Internal Nodes', r.internalNodes],
      ['Smallest Word', r.minWord || '–'],
      ['Largest Word', r.maxWord || '–']
    ];
    $('dKpis').innerHTML = kpis.map(([l, v]) => `<div class="kpi"><div class="k-val">${esc(v)}</div><div class="k-lbl">${esc(l)}</div></div>`).join('');
    $('dCats').innerHTML = r.categories.length ? r.categories.map(c => `<span class="chip">${esc(c)}</span>`).join('') : '<span class="empty">None yet.</span>';
    $('dFavs').innerHTML = r.favorites.length ? r.favorites.map(f => `<span class="chip">★ ${esc(f.word)}</span>`).join('') : '<span class="empty">No favorites yet.</span>';
    $('dRecAdd').innerHTML = r.recentAdded.length ? r.recentAdded.map(w => `<span class="chip">${esc(w)}</span>`).join('') : '<span class="empty">No recent additions.</span>';
    $('dRecSearch').innerHTML = r.recentSearched.length ? r.recentSearched.map(w => `<span class="chip">${esc(w)}</span>`).join('') : '<span class="empty">No recent searches.</span>';
  }
  $('dSampleBtn').onclick = async () => {
    const r = await api('/api/dict/sample', {});
    toast(r.message, r.ok);
    loadDashboard();
  };

  // ================= 2. Add New Word =================
  sections['dict-add'].innerHTML = `
    <div class="card" style="max-width:680px">
      <h2>Add or Update Dictionary Word</h2>
      <div class="row">
        <div class="grow"><label for="daWord">Word *</label><input id="daWord" type="text" style="width:100%" placeholder="e.g. Algorithm"></div>
        <div><label for="daCat">Category</label><select id="daCat">${catOptions(false)}</select></div>
        <div><label for="daMode">Insertion</label><select id="daMode"><option value="recursive">Recursive</option><option value="iterative">Iterative</option></select></div>
      </div>
      <div style="margin-bottom:10px">
        <label for="daMeaning">Meaning / Definition *</label>
        <textarea id="daMeaning" style="min-height:90px;font-family:inherit" placeholder="Enter clear definition…"></textarea>
      </div>
      <div style="margin-bottom:12px">
        <label for="daExample">Example Sentence</label>
        <input id="daExample" type="text" style="width:100%" placeholder="Optional usage example…">
      </div>
      <div class="row">
        <button class="btn primary" id="daBtn" type="button">Save Word to BST</button>
        <button class="btn" id="daClr" type="button">Clear</button>
      </div>
      <div id="daMsg" class="msg"></div>
      <div id="daPath" class="chips" style="margin-top:8px"></div>
    </div>`;

  $('daBtn').onclick = async () => {
    const r = await api('/api/dict/add', {
      word: $('daWord').value,
      meaning: $('daMeaning').value,
      category: $('daCat').value,
      example: $('daExample').value,
      mode: $('daMode').value
    });
    say($('daMsg'), r);
    $('daPath').textContent = '';
    if (!r.ok) { toast(r.message, false); return; }
    toast(r.message, true);
    refreshDictState();
    if (r.path && r.path.length) {
      $('daPath').innerHTML = '<span style="font-size:12px;color:var(--muted);align-self:center">BST Path:</span>' +
        r.path.map(p => `<span class="chip">${esc(p)}</span>`).join('');
    }
  };
  $('daClr').onclick = () => { $('daWord').value = $('daMeaning').value = $('daExample').value = ''; $('daMsg').textContent = ''; $('daPath').textContent = ''; };

  // ================= 3. Search Dictionary =================
  sections['dict-search'].innerHTML = `
    <div class="card">
      <h2>Exact Word Search &amp; Instant Suggestions</h2>
      <div class="row">
        <input id="dsQuery" class="grow" type="text" placeholder="Type a word to search (live suggestions appear below)…">
        <select id="dsMode"><option value="recursive">Recursive search</option><option value="iterative">Iterative search</option></select>
        <button class="btn primary" id="dsBtn" type="button">Search BST</button>
      </div>
      <div id="dsInstant" class="sugg-box"></div>
      <div id="dsOut"></div>
    </div>
    <div class="grid">
      <div class="card">
        <h2>Range Search (Alphabetical)</h2>
        <div class="row">
          <input id="drLow" class="grow" type="text" placeholder="From (e.g. a)">
          <input id="drHigh" class="grow" type="text" placeholder="To (e.g. d)">
          <button class="btn" id="drBtn" type="button">Find Range</button>
        </div>
        <div id="drOut" class="scroll" style="max-height:240px"></div>
      </div>
      <div class="card">
        <h2>K-th Smallest &amp; Lowest Common Ancestor</h2>
        <div class="row">
          <input id="dkVal" type="number" min="1" value="1">
          <button class="btn" id="dkBtn" type="button">Find K-th Smallest</button>
        </div>
        <div id="dkOut" class="msg" style="margin-bottom:12px"></div>
        <div class="row">
          <input id="dlcaA" class="grow" type="text" placeholder="Word A">
          <input id="dlcaB" class="grow" type="text" placeholder="Word B">
          <button class="btn" id="dlcaBtn" type="button">Find LCA</button>
        </div>
        <div id="dlcaOut" class="msg"></div>
      </div>
    </div>`;

  let dsTimer;
  $('dsQuery').addEventListener('input', () => {
    clearTimeout(dsTimer);
    const q = $('dsQuery').value.trim();
    if (!q) { $('dsInstant').textContent = ''; return; }
    dsTimer = setTimeout(async () => {
      const r = await api('/api/dict/suggest', { query: q, max: 5, dist: 3 });
      const box = $('dsInstant');
      box.textContent = '';
      if (!r.ok || !r.suggestions.length) return;
      r.suggestions.forEach(s => {
        const b = document.createElement('button');
        b.type = 'button'; b.className = 'sugg-btn';
        b.textContent = `${s.entry.word} (dist ${s.distance})`;
        b.onclick = () => { $('dsQuery').value = s.entry.word; runExactSearch(); };
        box.appendChild(b);
      });
    }, 150);
  });

  async function runExactSearch() {
    const q = $('dsQuery').value.trim();
    if (!q) return;
    const r = await api('/api/dict/search', { word: q, mode: $('dsMode').value });
    const out = $('dsOut');
    if (!r.ok) { out.innerHTML = `<div class="msg err">${esc(r.message)}</div>`; return; }

    let html = '';
    if (r.found && r.entry) {
      const e = r.entry;
      html += `<div class="word-card">
        <h3>${esc(e.word)} <span class="cat-pill">${esc(e.category)}</span>
          <span style="font-size:12px;color:var(--muted);font-weight:400">ID #${e.id} · Rank #${r.rank} · BF ${r.balanceFactor} · ${r.comparisons} comparison(s)</span>
        </h3>
        <p style="margin:6px 0">${esc(e.meaning)}</p>
        ${e.example ? `<p style="margin:4px 0;color:var(--muted);font-size:13px"><i>Example:</i> ${esc(e.example)}</p>` : ''}
      </div>`;
    } else {
      html += `<div class="msg err">Word "${esc(q)}" not found (${r.comparisons} comparisons).</div>`;
      if (r.suggestions && r.suggestions.length) {
        html += `<div style="margin-top:8px"><b style="font-size:13px">Did you mean:</b><div class="sugg-box" id="dsMissSugs"></div></div>`;
      }
    }

    html += `<div class="row" style="margin-top:10px;font-size:13px;color:var(--muted)">`;
    if (r.hasPred) html += `<span>Predecessor: <button class="btn small" data-jump="${esc(r.pred.word)}" type="button">${esc(r.pred.word)}</button></span>`;
    if (r.hasSucc) html += `<span>Successor: <button class="btn small" data-jump="${esc(r.succ.word)}" type="button">${esc(r.succ.word)}</button></span>`;
    html += `</div>`;
    if (r.path && r.path.length) {
      html += `<div class="chips" style="margin-top:8px"><span style="font-size:12px;color:var(--muted);align-self:center">Visited path:</span>` +
        r.path.map(p => `<span class="chip">${esc(p)}</span>`).join('') + `</div>`;
    }
    out.innerHTML = html;

    out.querySelectorAll('[data-jump]').forEach(b => b.onclick = () => { $('dsQuery').value = b.dataset.jump; runExactSearch(); });
    const ms = $('dsMissSugs');
    if (ms && r.suggestions) {
      r.suggestions.forEach(s => {
        const b = document.createElement('button');
        b.type = 'button'; b.className = 'sugg-btn';
        b.textContent = `${s.entry.word} (edit distance ${s.distance})`;
        b.onclick = () => { $('dsQuery').value = s.entry.word; runExactSearch(); };
        ms.appendChild(b);
      });
    }
    refreshDictState();
  }
  $('dsBtn').onclick = runExactSearch;
  $('dsQuery').addEventListener('keydown', e => { if (e.key === 'Enter') runExactSearch(); });

  $('drBtn').onclick = async () => {
    const r = await api('/api/dict/range', { low: $('drLow').value, high: $('drHigh').value });
    if (!r.ok) { $('drOut').innerHTML = `<div class="msg err">${esc(r.message)}</div>`; return; }
    renderEntriesTable($('drOut'), r.results);
  };
  $('dkBtn').onclick = async () => {
    const r = await api('/api/dict/kth', { k: $('dkVal').value });
    say($('dkOut'), r, r.ok ? `#${$('dkVal').value}: ${r.entry.word} — ${r.entry.meaning}` : '');
  };
  $('dlcaBtn').onclick = async () => {
    const r = await api('/api/dict/lca', { a: $('dlcaA').value, b: $('dlcaB').value });
    say($('dlcaOut'), r, r.ok ? `Lowest Common Ancestor: ${r.lca.word} (${r.lca.category})` : '');
  };

  // ================= 4. Prefix & Suffix Search =================
  sections['dict-affix'].innerHTML = `
    <div class="grid">
      <div class="card">
        <h2>Prefix Search (BST Pruned)</h2>
        <div class="row">
          <input id="dpPre" class="grow" type="text" placeholder="e.g. comp">
          <button class="btn primary" id="dpPreBtn" type="button">Search Prefix</button>
        </div>
        <div id="dpPreOut" class="scroll" style="max-height:280px"></div>
      </div>
      <div class="card">
        <h2>Suffix Search</h2>
        <div class="row">
          <input id="dpSuf" class="grow" type="text" placeholder="e.g. ing">
          <button class="btn primary" id="dpSufBtn" type="button">Search Suffix</button>
        </div>
        <div id="dpSufOut" class="scroll" style="max-height:280px"></div>
      </div>
    </div>
    <div class="grid">
      <div class="card">
        <h2>Search by Word Length</h2>
        <div class="row">
          <label>Min <input id="dpMinL" type="number" min="1" value="4"></label>
          <label>Max <input id="dpMaxL" type="number" min="1" value="8"></label>
          <button class="btn" id="dpLenBtn" type="button">Find by Length</button>
        </div>
        <div id="dpLenOut" class="scroll" style="max-height:260px"></div>
      </div>
      <div class="card">
        <h2>Filter by Category</h2>
        <div class="row">
          <select id="dpCat" class="grow">${catOptions(false)}</select>
          <button class="btn" id="dpCatBtn" type="button">Filter Category</button>
        </div>
        <div id="dpCatOut" class="scroll" style="max-height:260px"></div>
      </div>
    </div>`;

  $('dpPreBtn').onclick = async () => renderEntriesTable($('dpPreOut'), (await api('/api/dict/prefix', { prefix: $('dpPre').value })).results);
  $('dpSufBtn').onclick = async () => renderEntriesTable($('dpSufOut'), (await api('/api/dict/suffix', { suffix: $('dpSuf').value })).results);
  $('dpLenBtn').onclick = async () => renderEntriesTable($('dpLenOut'), (await api('/api/dict/length', { min: $('dpMinL').value, max: $('dpMaxL').value })).results);
  $('dpCatBtn').onclick = async () => renderEntriesTable($('dpCatOut'), (await api('/api/dict/category', { category: $('dpCat').value })).results);

  // ================= 5. Smart Suggestions =================
  sections['dict-suggest'].innerHTML = `
    <div class="card">
      <h2>Levenshtein Edit Distance Suggestions</h2>
      <div class="row">
        <input id="dsugQ" class="grow" type="text" placeholder="Enter misspelled or partial word (e.g. algorthm, compuer)…">
        <label>Max distance <input id="dsugDist" type="number" min="1" max="6" value="3"></label>
        <button class="btn primary" id="dsugBtn" type="button">Get Top 5 Suggestions</button>
      </div>
      <div id="dsugOut"></div>
    </div>`;

  $('dsugBtn').onclick = async () => {
    const r = await api('/api/dict/suggest', { query: $('dsugQ').value, max: 5, dist: $('dsugDist').value });
    const out = $('dsugOut');
    if (!r.ok || !r.suggestions.length) {
      out.innerHTML = '<div class="empty">No close suggestions found within that edit distance.</div>';
      return;
    }
    out.innerHTML = r.suggestions.map(s => `
      <div class="word-card">
        <h3>${esc(s.entry.word)} <span class="cat-pill">Edit distance: ${s.distance}</span> <span class="cat-pill">${esc(s.entry.category)}</span></h3>
        <p style="margin:4px 0">${esc(s.entry.meaning)}</p>
      </div>`).join('');
  };

  // ================= 6. Dictionary Explorer =================
  sections['dict-explorer'].innerHTML = `
    <div class="card" id="deEditCard" hidden>
      <h2>Edit Word: <span id="deEditWord"></span></h2>
      <div class="row">
        <select id="deEditCat">${catOptions(false)}</select>
        <input id="deEditEx" class="grow" type="text" placeholder="Example sentence">
      </div>
      <textarea id="deEditMean" style="min-height:80px;font-family:inherit;margin-bottom:8px"></textarea>
      <div class="row">
        <button class="btn primary" id="deSaveEdit" type="button">Save Changes</button>
        <button class="btn" id="deCancelEdit" type="button">Cancel</button>
      </div>
    </div>
    <div class="card">
      <div class="card-head">
        <h2>Dictionary Entries</h2><div class="spacer"></div>
        <div class="tabs" id="deTravTabs" style="margin-bottom:0">
          <button class="btn small active" data-t="inorder" type="button">Inorder (A–Z)</button>
          <button class="btn small" data-t="preorder" type="button">Preorder</button>
          <button class="btn small" data-t="postorder" type="button">Postorder</button>
          <button class="btn small" data-t="levelorder" type="button">Level-order</button>
        </div>
      </div>
      <div id="deTable" class="scroll" style="max-height:520px"></div>
    </div>`;

  let explorerOrder = 'inorder', editingWord = '';
  async function loadExplorer() {
    const r = await api('/api/dict/traversals');
    if (!r.ok) return;
    renderEntriesTable($('deTable'), r[explorerOrder], {
      actions: true,
      onChange: () => { loadExplorer(); refreshDictState(); },
      onEdit: e => {
        editingWord = e.word;
        $('deEditWord').textContent = e.word;
        $('deEditMean').value = e.meaning;
        $('deEditCat').value = CATEGORIES.includes(e.category) ? e.category : 'General English';
        $('deEditEx').value = e.example || '';
        $('deEditCard').hidden = false;
        $('deEditCard').scrollIntoView({ behavior: 'smooth', block: 'nearest' });
      }
    });
  }
  $('deTravTabs').onclick = e => {
    if (!e.target.dataset.t) return;
    explorerOrder = e.target.dataset.t;
    $('deTravTabs').querySelectorAll('button').forEach(b => b.classList.toggle('active', b === e.target));
    loadExplorer();
  };
  $('deCancelEdit').onclick = () => { $('deEditCard').hidden = true; };
  $('deSaveEdit').onclick = async () => {
    const r = await api('/api/dict/update', {
      word: editingWord, meaning: $('deEditMean').value,
      category: $('deEditCat').value, example: $('deEditEx').value
    });
    toast(r.message, r.ok);
    if (r.ok) { $('deEditCard').hidden = true; loadExplorer(); }
  };

  // ================= 7. BST Visualization (Interactive Zoom/Pan + Step-by-Step) =================
  sections['dict-tree'].innerHTML = `
    <div class="card">
      <div class="row">
        <input id="dtWord" class="grow" type="text" placeholder="Enter word to search, insert, or delete in tree…">
        <button class="btn primary" id="dtSearchBtn" type="button">Animate Search</button>
        <button class="btn" id="dtInsertBtn" type="button">Insert &amp; Animate</button>
        <button class="btn danger" id="dtDeleteBtn" type="button">Delete &amp; Animate</button>
      </div>
      <div class="row" style="margin-top:6px">
        <span id="dtInfo" style="font-size:13px;color:var(--muted)">Nodes: 0 · Height: 0</span>
        <div class="spacer"></div>
        <button class="btn small" id="dtZoomIn" type="button">+ Zoom</button>
        <button class="btn small" id="dtZoomOut" type="button">− Zoom</button>
        <button class="btn small" id="dtResetView" type="button">Reset View</button>
      </div>
      <div class="dict-treewrap" id="dtWrap">
        <svg id="dtSvg"><g id="dtViewport"></g></svg>
      </div>
      <div id="dtSteps" class="chips" style="margin-top:10px"></div>
    </div>`;

  let dtPan = { x: 20, y: 30, scale: 1, drag: false, sx: 0, sy: 0 }, dtAnimToken = 0;
  const dtViewport = $('dtViewport');
  const applyDtTransform = () => dtViewport.setAttribute('transform', `translate(${dtPan.x},${dtPan.y}) scale(${dtPan.scale})`);

  $('dtZoomIn').onclick = () => { dtPan.scale = Math.min(2.5, dtPan.scale * 1.2); applyDtTransform(); };
  $('dtZoomOut').onclick = () => { dtPan.scale = Math.max(0.25, dtPan.scale / 1.2); applyDtTransform(); };
  $('dtResetView').onclick = () => { dtPan = { x: 20, y: 30, scale: 1, drag: false, sx: 0, sy: 0 }; applyDtTransform(); loadDictTree(); };
  $('dtWrap').addEventListener('wheel', e => {
    e.preventDefault();
    dtPan.scale = Math.max(0.25, Math.min(2.5, dtPan.scale * (e.deltaY < 0 ? 1.12 : 0.89)));
    applyDtTransform();
  }, { passive: false });
  $('dtWrap').addEventListener('pointerdown', e => {
    dtPan.drag = true; dtPan.sx = e.clientX - dtPan.x; dtPan.sy = e.clientY - dtPan.y;
  });
  addEventListener('pointermove', e => {
    if (!dtPan.drag) return;
    dtPan.x = e.clientX - dtPan.sx; dtPan.y = e.clientY - dtPan.sy;
    applyDtTransform();
  });
  addEventListener('pointerup', () => { dtPan.drag = false; });

  const dtNodeEls = new Map();
  async function loadDictTree() {
    const r = await api('/api/dict/tree');
    if (!r.ok) return;
    $('dtInfo').textContent = `Nodes: ${r.count} · Height: ${r.height} (drag to pan, scroll to zoom)`;
    dtViewport.textContent = '';
    dtNodeEls.clear();
    if (!r.tree) {
      dtViewport.innerHTML = '<text x="40" y="50" fill="var(--muted)" font-size="14">Dictionary BST is empty.</text>';
      return;
    }
    const items = [];
    let idx = 0;
    (function walk(n, d, parent, side) {
      if (!n) return;
      walk(n.l, d + 1, n, 'L');
      items.push({ n, x: idx++ * 116 + 64, y: d * 78 + 36, parent, side });
      walk(n.r, d + 1, n, 'R');
    })(r.tree, 0, null, '');

    const posMap = new Map(items.map(it => [it.n.id, it]));
    const NS = 'http://www.w3.org/2000/svg';
    items.forEach(it => {
      if (!it.parent) return;
      const p = posMap.get(it.parent.id);
      const ln = document.createElementNS(NS, 'line');
      ln.setAttribute('class', 'dict-edge');
      ln.setAttribute('x1', p.x); ln.setAttribute('y1', p.y + 18);
      ln.setAttribute('x2', it.x); ln.setAttribute('y2', it.y - 18);
      dtViewport.appendChild(ln);
      const lbl = document.createElementNS(NS, 'text');
      lbl.setAttribute('class', 'dict-edge-lbl');
      lbl.setAttribute('x', (p.x + it.x) / 2 + (it.side === 'L' ? -8 : 8));
      lbl.setAttribute('y', (p.y + it.y) / 2);
      lbl.textContent = it.side;
      dtViewport.appendChild(lbl);
    });
    items.forEach(it => {
      const g = document.createElementNS(NS, 'g');
      g.setAttribute('class', 'dict-node');
      g.setAttribute('transform', `translate(${it.x},${it.y})`);
      const rect = document.createElementNS(NS, 'rect');
      rect.setAttribute('x', -52); rect.setAttribute('y', -18);
      rect.setAttribute('width', 104); rect.setAttribute('height', 36);
      const t1 = document.createElementNS(NS, 'text');
      t1.setAttribute('class', 'w'); t1.setAttribute('y', -1);
      t1.textContent = it.n.word.length > 11 ? it.n.word.slice(0, 10) + '…' : it.n.word;
      const t2 = document.createElementNS(NS, 'text');
      t2.setAttribute('class', 'meta'); t2.setAttribute('y', 12);
      t2.textContent = `L${it.n.level} · BF ${it.n.bf}`;
      g.append(rect, t1, t2);
      dtViewport.appendChild(g);
      dtNodeEls.set(it.n.word.toLowerCase(), g);
    });
    applyDtTransform();
  }

  async function animateDictPath(path, outcome) {
    const tok = ++dtAnimToken;
    dtNodeEls.forEach(g => g.classList.remove('visit', 'found', 'miss'));
    const steps = $('dtSteps');
    steps.textContent = '';
    for (let i = 0; i < path.length; i++) {
      if (tok !== dtAnimToken) return;
      const g = dtNodeEls.get(path[i].toLowerCase());
      if (g) g.classList.add('visit');
      const chip = document.createElement('span');
      chip.className = 'chip on';
      chip.textContent = `Cmp ${i + 1}: ${path[i]}`;
      steps.appendChild(chip);
      await sleep(dur(380) || 220);
      chip.classList.remove('on');
    }
    if (path.length && outcome !== 'none') {
      const last = dtNodeEls.get(path[path.length - 1].toLowerCase());
      if (last) last.classList.add(outcome);
    }
  }

  $('dtSearchBtn').onclick = async () => {
    const w = $('dtWord').value.trim();
    if (!w) return;
    await loadDictTree();
    const r = await api('/api/dict/search', { word: w, mode: 'recursive' });
    await animateDictPath(r.path || [], r.found ? 'found' : 'miss');
    toast(r.found ? `Found "${r.entry.word}" in ${r.comparisons} comparison(s)` : `"${w}" not found (${r.comparisons} comparisons)`, r.found);
  };
  $('dtInsertBtn').onclick = async () => {
    const w = $('dtWord').value.trim();
    if (!w) return;
    const r = await api('/api/dict/add', { word: w, meaning: `Added via BST Visualizer for ${w}`, category: 'General English', example: '', mode: 'recursive' });
    toast(r.message, r.ok);
    if (!r.ok) return;
    await loadDictTree();
    await animateDictPath(r.path || [], 'found');
    refreshDictState();
  };
  $('dtDeleteBtn').onclick = async () => {
    const w = $('dtWord').value.trim();
    if (!w) return;
    const r = await api('/api/dict/delete', { word: w });
    toast(r.message, r.ok);
    if (r.path && r.path.length) await animateDictPath(r.path, 'miss');
    await loadDictTree();
    refreshDictState();
  };

  // ================= 8. BST Analytics & Performance Experiment =================
  sections['dict-analytics'].innerHTML = `
    <div class="kpi-grid" id="daKpis"></div>
    <div class="card">
      <div class="card-head">
        <h2>Insertion Order Performance Experiment</h2><div class="spacer"></div>
        <label>Words <input id="dExpCount" type="number" min="20" max="1000" value="300"></label>
        <button class="btn primary" id="dExpBtn" type="button">Run Real C++ Experiment</button>
      </div>
      <div id="dExpOut" class="scroll"></div>
      <p style="color:var(--muted);font-size:13px;margin-bottom:0">
        <b>Why sorted insertion skews a BST:</b> Inserting alphabetically sorted (or reverse-sorted) words attaches every new node exclusively to the right (or left) child, degenerating the BST into a linked list of height <i>N</i> with <i>O(N)</i> search time instead of <i>O(log N)</i>.
      </p>
    </div>`;

  async function loadAnalytics() {
    const r = await api('/api/dict/analytics');
    if (!r.ok) return;
    const a = r.analytics;
    const rows = [
      ['Total Words', a.totalWords], ['Tree Height', a.height],
      ['Leaf Nodes', a.leafNodes], ['Internal Nodes', a.internalNodes],
      ['Min Depth', a.minDepth], ['Max Depth', a.maxDepth],
      ['Avg Depth', a.avgDepth.toFixed(2)], ['Total Comparisons', a.totalComparisons],
      ['Successful Searches', a.successfulSearches], ['Unsuccessful Searches', a.unsuccessfulSearches]
    ];
    $('daKpis').innerHTML = rows.map(([l, v]) => `<div class="kpi"><div class="k-val">${esc(v)}</div><div class="k-lbl">${esc(l)}</div></div>`).join('');
  }
  $('dExpBtn').onclick = async () => {
    $('dExpOut').innerHTML = '<div class="progress"><span class="spinner"></span>Running C++ insertion & search experiment…</div>';
    const r = await api('/api/dict/experiment', { count: $('dExpCount').value });
    if (!r.ok) return;
    $('dExpOut').innerHTML = `<table><thead><tr><th>Insertion Order</th><th>Words</th><th>Height</th><th>Avg Cmp</th><th>Max Cmp</th><th>Insert (µs)</th><th>Search All (µs)</th></tr></thead><tbody>` +
      r.rows.map(x => `<tr><td><b>${esc(x.orderName)}</b></td><td>${x.count}</td><td>${x.height}</td><td>${x.avgComparisons.toFixed(2)}</td><td>${x.maxComparisons}</td><td>${x.insertTimeUs.toFixed(1)}</td><td>${x.searchTimeUs.toFixed(1)}</td></tr>`).join('') +
      `</tbody></table>`;
  };

  // ================= 9. AVL vs BST Comparison =================
  sections['dict-avl'].innerHTML = `
    <div class="card">
      <div class="card-head">
        <h2>Dictionary BST vs AVL Tree</h2><div class="spacer"></div>
        <button class="btn primary" id="dAvlBtn" type="button">Compare Current Dictionary</button>
      </div>
      <div id="dAvlOut"><div class="empty">Click "Compare Current Dictionary" to benchmark identical words in both trees.</div></div>
    </div>`;

  $('dAvlBtn').onclick = async () => {
    const r = await api('/api/dict/compare-avl');
    if (!r.ok) return;
    const c = r.comparison;
    if (!c.count) { $('dAvlOut').innerHTML = '<div class="empty">Dictionary is empty. Add or load sample words first.</div>'; return; }
    $('dAvlOut').innerHTML = `
      <table><thead><tr><th>Metric (${c.count} words)</th><th>Dictionary BST</th><th>Dictionary AVL</th></tr></thead><tbody>
        <tr><td>Tree Height</td><td>${c.bstHeight}</td><td>${c.avlHeight}</td></tr>
        <tr><td>Average Search Comparisons</td><td>${c.bstAvgCmp.toFixed(2)}</td><td>${c.avlAvgCmp.toFixed(2)}</td></tr>
        <tr><td>Worst-Case Comparisons</td><td>${c.bstMaxCmp}</td><td>${c.avlMaxCmp}</td></tr>
        <tr><td>Insertion Time (µs)</td><td>${c.bstInsertUs.toFixed(1)}</td><td>${c.avlInsertUs.toFixed(1)}</td></tr>
        <tr><td>Full Search Pass Time (µs)</td><td>${c.bstSearchUs.toFixed(1)}</td><td>${c.avlSearchUs.toFixed(1)}</td></tr>
      </tbody></table>
      <p style="margin-top:12px;font-size:13px;color:var(--muted)">
        AVL Rotations performed during build: <b>LL:</b> ${c.llRotations} · <b>RR:</b> ${c.rrRotations} · <b>LR:</b> ${c.lrRotations} · <b>RL:</b> ${c.rlRotations}
      </p>`;
  };

  // ================= 10. Dictionary Import & Export =================
  sections['dict-io'].innerHTML = `
    <div class="grid">
      <div class="card">
        <h2>Import Dictionary (.txt or .csv)</h2>
        <p style="font-size:13px;color:var(--muted)">CSV format: <code>word,meaning,category,example</code><br>TXT format: <code>word | meaning | category | example</code></p>
        <div class="checks"><label><input type="checkbox" id="dImpUpd" checked> Update existing duplicate words</label></div>
        <div class="row">
          <button class="btn primary" id="dImpBtn" type="button">Upload .txt / .csv File</button>
          <input id="dImpFile" type="file" accept=".txt,.csv,text/plain,text/csv" hidden>
          <span class="progress" id="dImpProg" hidden><span class="spinner"></span>Importing…</span>
        </div>
        <div id="dImpMsg" class="msg"></div>
        <div id="dImpErrs" class="scroll" style="max-height:180px"></div>
      </div>
      <div class="card">
        <h2>Export Dictionary</h2>
        <div class="row">
          <select id="dExpScope">
            <option value="all">Complete Dictionary (A–Z)</option>
            <option value="category">Selected Category</option>
            <option value="prefix">Prefix Filter</option>
            <option value="suffix">Suffix Filter</option>
          </select>
          <select id="dExpFmt"><option value="csv">CSV (.csv)</option><option value="txt">Text (.txt)</option></select>
        </div>
        <div class="row"><input id="dExpFilter" class="grow" type="text" placeholder="Filter (category name, prefix, or suffix)…"></div>
        <button class="btn primary" id="dExpDlBtn" type="button">Export &amp; Download</button>
      </div>
    </div>`;

  $('dImpBtn').onclick = () => $('dImpFile').click();
  $('dImpFile').onchange = async e => {
    const f = e.target.files[0]; e.target.value = '';
    if (!f) return;
    const fmt = /\.csv$/i.test(f.name) ? 'csv' : 'txt';
    $('dImpProg').hidden = false;
    const text = await f.text();
    const r = await api('/api/dict/import', { text, format: fmt, updateDuplicates: $('dImpUpd').checked ? '1' : '0' });
    $('dImpProg').hidden = true;
    say($('dImpMsg'), r);
    $('dImpErrs').innerHTML = (r.report && r.report.errors.length)
      ? '<ul>' + r.report.errors.map(er => `<li style="font-size:12px;color:var(--err)">${esc(er)}</li>`).join('') + '</ul>'
      : '';
    refreshDictState();
  };
  $('dExpDlBtn').onclick = async () => {
    const r = await api('/api/dict/export', { scope: $('dExpScope').value, format: $('dExpFmt').value, filter: $('dExpFilter').value });
    if (!r.ok) { toast(r.message, false); return; }
    dlText(r.filename, r.content, $('dExpFmt').value === 'csv' ? 'text/csv;charset=utf-8' : 'text/plain;charset=utf-8');
  };

  // ================= 11. Document Vocabulary Analysis =================
  sections['dict-doc'].innerHTML = `
    <div class="card">
      <h2>Upload .txt Document for Vocabulary Analysis</h2>
      <div class="row">
        <button class="btn primary" id="dDocUploadBtn" type="button">Upload .txt Document</button>
        <input id="dDocFile" type="file" accept=".txt,text/plain" hidden>
        <button class="btn" id="dDocExpTxt" type="button" disabled>Export Report (.txt)</button>
        <button class="btn" id="dDocExpCsv" type="button" disabled>Export Report (.csv)</button>
        <span id="dDocName" style="font-size:13px;color:var(--muted)">No document analyzed yet.</span>
      </div>
      <div id="dDocOut"></div>
    </div>`;

  let lastDocReport = null;
  $('dDocUploadBtn').onclick = () => $('dDocFile').click();
  $('dDocFile').onchange = async e => {
    const f = e.target.files[0]; e.target.value = '';
    if (!f) return;
    if (!/\.txt$/i.test(f.name)) { toast('Only .txt documents are supported.', false); return; }
    $('dDocName').textContent = `Analyzing ${f.name}…`;
    const r = await api('/api/dict/analyze-doc', { filename: f.name, text: await f.text() });
    if (!r.ok) { toast(r.message, false); $('dDocName').textContent = r.message; return; }
    lastDocReport = r;
    $('dDocName').textContent = `Analyzed: ${f.name}`;
    $('dDocExpTxt').disabled = $('dDocExpCsv').disabled = false;
    const a = r.analysis;
    $('dDocOut').innerHTML = `
      <div class="kpi-grid" style="margin-top:12px">
        <div class="kpi"><div class="k-val">${a.totalWords}</div><div class="k-lbl">Total Words</div></div>
        <div class="kpi"><div class="k-val">${a.uniqueWords}</div><div class="k-lbl">Unique Words</div></div>
        <div class="kpi"><div class="k-val">${a.recognizedUnique}</div><div class="k-lbl">Recognized Unique</div></div>
        <div class="kpi"><div class="k-val">${a.unrecognizedUnique}</div><div class="k-lbl">Unrecognized Unique</div></div>
      </div>
      <div class="grid">
        <div><h3>Category Distribution</h3>${a.categories.length ? a.categories.map(c => `<div class="chip" style="margin:3px">${esc(c.category)}: ${c.uniqueWords} unique (${c.totalOccurrences}x)</div>`).join('') : '<div class="empty">None recognized.</div>'}</div>
        <div><h3>Most Frequent Words</h3>${a.mostFrequent.map(w => `<span class="chip" style="margin:3px">${esc(w.word)} (${w.count})</span>`).join('')}</div>
      </div>
      <h3 style="margin-top:12px">Rare Words (Count = 1)</h3>
      <div class="chips">${a.rareWords.length ? a.rareWords.slice(0, 40).map(w => `<span class="chip">${esc(w.word)}</span>`).join('') : '<span class="empty">None</span>'}</div>
      <h3 style="margin-top:14px">Unrecognized Words &amp; Suggested Corrections</h3>
      <div id="dDocUnrec" class="scroll" style="max-height:300px"></div>`;

    const unrecBox = $('dDocUnrec');
    if (!a.unrecognized.length) {
      unrecBox.innerHTML = '<div class="empty">All words were recognized in the dictionary!</div>';
    } else {
      const tbl = document.createElement('table');
      tbl.innerHTML = '<thead><tr><th>Word</th><th>Count</th><th>Suggestions</th><th>Action</th></tr></thead>';
      const tb = document.createElement('tbody');
      a.unrecognized.forEach(u => {
        const tr = document.createElement('tr');
        tr.innerHTML = `<td><b>${esc(u.word)}</b></td><td>${u.count}</td><td>${u.suggestions.length ? esc(u.suggestions.join(', ')) : '–'}</td>`;
        const td = document.createElement('td');
        const btn = document.createElement('button');
        btn.className = 'btn small primary'; btn.type = 'button'; btn.textContent = 'Add to Dictionary';
        btn.onclick = async () => {
          const meaning = prompt(`Enter meaning for "${u.word}":`, `Vocabulary word from ${f.name}`);
          if (!meaning) return;
          const addRes = await api('/api/dict/add', { word: u.word, meaning, category: 'General English', example: '', mode: 'recursive' });
          toast(addRes.message, addRes.ok);
          if (addRes.ok) { btn.disabled = true; btn.textContent = 'Added'; refreshDictState(); }
        };
        td.appendChild(btn); tr.appendChild(td); tb.appendChild(tr);
      });
      tbl.appendChild(tb); unrecBox.appendChild(tbl);
    }
  };
  $('dDocExpTxt').onclick = () => lastDocReport && dlText('vocabulary_analysis.txt', lastDocReport.reportTxt);
  $('dDocExpCsv').onclick = () => lastDocReport && dlText('vocabulary_analysis.csv', lastDocReport.reportCsv, 'text/csv;charset=utf-8');

  // ================= 12. Search History =================
  sections['dict-history'].innerHTML = `
    <div class="card">
      <div class="card-head">
        <h2>Dictionary Search History</h2><div class="spacer"></div>
        <button class="btn small danger" id="dHistClr" type="button">Clear History</button>
      </div>
      <div id="dHistOut" class="scroll" style="max-height:440px"></div>
    </div>`;

  async function loadHistory() {
    const r = await refreshDictState();
    const out = $('dHistOut');
    if (!r.ok || !r.history.length) { out.innerHTML = '<div class="empty">No search history recorded yet.</div>'; return; }
    out.innerHTML = `<table><thead><tr><th>#</th><th>Query</th><th>Mode</th><th>Result</th><th>Comparisons</th></tr></thead><tbody>` +
      r.history.map(h => `<tr><td>${h.id}</td><td><b>${esc(h.query)}</b></td><td>${esc(h.mode)}</td><td>${h.found ? `<span class="good">Found (${esc(h.matchedWord)})</span>` : '<span class="bad">Not found</span>'}</td><td>${h.comparisons}</td></tr>`).join('') +
      `</tbody></table>`;
  }
  $('dHistClr').onclick = async () => { const r = await api('/api/dict/clear-history', {}); toast(r.message, r.ok); loadHistory(); };

  // ================= 13. Settings & Backup =================
  sections['dict-backup'].innerHTML = `
    <div class="card" style="max-width:680px">
      <h2>Dictionary Backup &amp; Restore</h2>
      <div class="row" style="margin-bottom:12px">
        <button class="btn primary" id="dbSample" type="button">Load Sample Dictionary</button>
        <button class="btn" id="dbExport" type="button">Download Full Backup</button>
        <button class="btn" id="dbRestoreBtn" type="button">Restore Backup File</button>
        <input id="dbRestoreFile" type="file" accept=".txt,text/plain" hidden>
        <button class="btn danger" id="dbClear" type="button">Clear Dictionary</button>
      </div>
      <div class="checks"><label><input type="checkbox" id="dbReplace" checked> Replace existing dictionary on restore (uncheck to merge without duplicates)</label></div>
      <div id="dbMsg" class="msg"></div>
      <p style="color:var(--muted);font-size:13px;margin-bottom:0">Backups save all words, definitions, categories, examples, favorites, and preorder tree shape to <code>dictionary_backup.txt</code>.</p>
    </div>`;

  $('dbSample').onclick = async () => { const r = await api('/api/dict/sample', {}); say($('dbMsg'), r); toast(r.message, r.ok); refreshDictState(); };
  $('dbExport').onclick = async () => { const r = await api('/api/dict/backup'); if (r.ok) dlText(r.filename, r.content); };
  $('dbRestoreBtn').onclick = () => $('dbRestoreFile').click();
  $('dbRestoreFile').onchange = async e => {
    const f = e.target.files[0]; e.target.value = '';
    if (!f) return;
    const r = await api('/api/dict/restore', { text: await f.text(), replace: $('dbReplace').checked ? '1' : '0' });
    say($('dbMsg'), r); toast(r.message, r.ok); refreshDictState();
  };
  $('dbClear').onclick = async () => {
    if (!confirm('Clear all words from the Smart Dictionary?')) return;
    const r = await api('/api/dict/clear', {}); say($('dbMsg'), r); toast(r.message, r.ok); refreshDictState();
  };

  // Hook page open events
  function onPageOpen(page) {
    if (page === 'dict-dashboard') loadDashboard();
    else if (page === 'dict-explorer') loadExplorer();
    else if (page === 'dict-tree') loadDictTree();
    else if (page === 'dict-analytics') loadAnalytics();
    else if (page === 'dict-history') loadHistory();
  }
  addEventListener('hashchange', () => onPageOpen(currentPage));
  route();
  refreshDictState();
  onPageOpen(currentPage);
})();
