import React, {useEffect, useMemo, useState} from 'react';
import Layout from '@theme/Layout';
import Head from '@docusaurus/Head';
import Link from '@docusaurus/Link';
import useBaseUrl from '@docusaurus/useBaseUrl';

type SearchEntry = {title: string; url: string; text: string};

export default function SearchPage(): React.JSX.Element {
  const [entries, setEntries] = useState<SearchEntry[]>([]);
  const [query, setQuery] = useState('');
  const [error, setError] = useState('');
  const indexUrl = useBaseUrl('/search-index.json');

  useEffect(() => {
    let active = true;
    fetch(indexUrl)
      .then((response) => {
        if (!response.ok) throw new Error(`search index returned ${response.status}`);
        return response.json();
      })
      .then((data: SearchEntry[]) => { if (active) setEntries(data); })
      .catch((reason: Error) => { if (active) setError(reason.message); });
    return () => { active = false; };
  }, [indexUrl]);

  const results = useMemo(() => {
    const needle = query.trim().toLowerCase();
    if (!needle) return [];
    const terms = needle.split(/\s+/).filter(Boolean);
    return entries.filter((entry) => {
      const haystack = `${entry.title} ${entry.text}`.toLowerCase();
      return terms.every((term) => haystack.includes(term));
    }).slice(0, 100);
  }, [entries, query]);

  return (
    <Layout>
      <Head>
        <title>Search</title>
        <meta name="description" content="Local full-text search across the generated Windows 3.1 source documentation" />
      </Head>
      <main className="container margin-vert--lg">
        <h1>Search the source documentation</h1>
        <p>Search runs locally in your browser against the generated full-text index; no query is sent to a third party.</p>
        <label htmlFor="docgen-search" style={{display: 'block', fontWeight: 700, marginBottom: '0.5rem'}}>
          Search functions, files, declarations and source text
        </label>
        <input
          id="docgen-search"
          type="search"
          value={query}
          onChange={(event) => setQuery(event.target.value)}
          placeholder="For example: CalcWndProc or GlobalAlloc"
          style={{width: '100%', maxWidth: '48rem', padding: '0.75rem', fontSize: '1rem'}}
        />
        {error && <p role="alert">Search index could not be loaded: {error}</p>}
        <p role="status" aria-live="polite">
          {!error && query.trim()
            ? `${results.length} result(s) shown${results.length === 100 ? ' (first 100)' : ''}.`
            : ''}
        </p>
        <ul>
          {results.map((entry) => (
            <li key={entry.url} style={{marginBottom: '0.75rem'}}>
              <Link to={entry.url}>{entry.title}</Link>
            </li>
          ))}
        </ul>
      </main>
    </Layout>
  );
}
