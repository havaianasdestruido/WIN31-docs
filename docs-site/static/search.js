// Standalone search for the merged static documentation site.
// Relative URLs keep GitHub Pages and the local preview on the same origin.
(() => {
  const input = document.getElementById('docgen-search');
  if (!input) return;
  const list = document.querySelector('main ul');
  const status = document.querySelector('main [role="status"]');
  const script = document.currentScript;
  const base = new URL('.', script ? script.src : document.baseURI);
  const indexUrl = new URL('search-index.json', base);
  let entries = [];
  let loaded = false;
  let loadError = '';
  let loadingPromise = null;

  const showStatus = (message) => {
    if (!status) return;
    status.textContent = message;
  };

  const render = () => {
    if (!list) return;
    const query = input.value.trim().toLowerCase();
    list.replaceChildren();
    if (!query) {
      showStatus('');
      return;
    }
    if (loadError) {
      showStatus(`Search index could not be loaded: ${loadError}`);
      return;
    }
    if (!loaded) {
      loadIndex();
      showStatus('Loading search index…');
      return;
    }
    const terms = query.split(/\s+/).filter(Boolean);
    const matches = entries.filter((entry) => {
      const haystack = `${entry.title} ${entry.text}`.toLowerCase();
      return terms.every((term) => haystack.includes(term));
    }).slice(0, 100);
    for (const entry of matches) {
      const item = document.createElement('li');
      const link = document.createElement('a');
      const route = entry.url === '/' ? '' : entry.url.replace(/^\/+/, '').replace(/\/?$/, '/');
      link.href = new URL(route, base).href;
      link.textContent = entry.title;
      item.appendChild(link);
      list.appendChild(item);
    }
    showStatus(`${matches.length} result(s) shown${matches.length === 100 ? ' (first 100)' : ''}.`);
  };

  const loadIndex = () => {
    if (loadingPromise || loaded || loadError) return loadingPromise;
    showStatus('Loading search index…');
    loadingPromise = fetch(indexUrl)
      .then((response) => {
        if (!response.ok) throw new Error(`search index returned ${response.status}`);
        return response.json();
      })
      .then((data) => {
        entries = Array.isArray(data) ? data : [];
        loaded = true;
        render();
      })
      .catch((reason) => {
        loadError = reason.message;
        render();
      });
    return loadingPromise;
  };

  input.addEventListener('input', render);
  showStatus('');
})();
