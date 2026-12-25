import React, {useEffect, useMemo, useState} from 'react';
import Layout from '@theme/Layout';
import Link from '@docusaurus/Link';
import useBaseUrl from '@docusaurus/useBaseUrl';

export default function SearchPage() {
  const [query, setQuery] = useState('');
  const [items, setItems] = useState([]);
  const indexUrl = useBaseUrl('/search-index.json');
  useEffect(() => {
    let active = true;
    fetch(indexUrl)
      .then((response) => response.ok ? response.json() : [])
      .then((data) => { if (active) setItems(data); })
      .catch(() => { if (active) setItems([]); });
    return () => { active = false; };
  }, [indexUrl]);
  const results = useMemo(() => {
    const q = query.trim().toLowerCase();
    if (!q) return items.slice(0, 50);
    return items.filter((item) =>
      `${item.title} ${item.description} ${item.kind}`.toLowerCase().includes(q)).slice(0, 100);
  }, [items, query]);
  return (
    <Layout title="Search" description="Local full-text search of generated WIN31 source pages">
      <main className="container margin-vert--lg">
        <h1>Search source documentation</h1>
        <p>Search runs locally in your browser; no external search service is used.</p>
        <input
          className="search-input"
          type="search"
          aria-label="Search documentation"
          placeholder="Function, file, macro, or keyword"
          value={query}
          onChange={(event) => setQuery(event.target.value)}
        />
        <p aria-live="polite">{results.length} result(s)</p>
        <ul className="search-results">
          {results.map((item) => (
            <li key={item.url}>
              <Link to={item.url}>{item.title}</Link>
              <p>{item.description}</p>
            </li>
          ))}
        </ul>
      </main>
    </Layout>
  );
}
