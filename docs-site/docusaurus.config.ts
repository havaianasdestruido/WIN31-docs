import type { Config } from '@docusaurus/types';
import type * as Preset from '@docusaurus/preset-classic';

// WIN31-docs site configuration. Docs are served from the site root
// (routeBasePath '/') so generated slugs such as /functions/calc/addints
// map directly to final URLs under baseUrl.
const siteUrl = 'https://havaianasdestruido.github.io';
const baseUrl = '/WIN31-docs/';

const config: Config = {
  title: 'WIN31-docs',
  tagline: 'Generated API reference for the Windows 3.1 / DOS source tree',
  favicon: 'img/logo.svg',

  // GitHub Pages
  url: siteUrl,
  baseUrl,
  organizationName: 'havaianasdestruido',
  projectName: 'WIN31-docs',
  trailingSlash: false,

  onBrokenLinks: 'throw',

  markdown: {
    hooks: {
      onBrokenMarkdownLinks: 'throw',
    },
  },

  i18n: {
    defaultLocale: 'en',
    locales: ['en'],
  },

  presets: [
    [
      'classic',
      {
        docs: {
          routeBasePath: '/',
          sidebarPath: './sidebars.ts',
          showLastUpdateTime: false,
          showLastUpdateAuthor: false,
        },
        blog: false,
        theme: {
          customCss: './src/css/custom.css',
        },
        sitemap: {
          changefreq: 'weekly',
          priority: 0.5,
        },
      } satisfies Preset.Options,
    ],
  ],

  plugins: [
    [
      require.resolve('@easyops-cn/docusaurus-search-local'),
      {
        hashed: true,
        language: ['en'],
      },
    ],
  ],

  headTags: [
    {
      tagName: 'meta',
      attributes: {
        property: 'og:image',
        content: `${siteUrl}${baseUrl}img/social-card.svg`,
      },
    },
    {
      tagName: 'meta',
      attributes: {
        name: 'twitter:card',
        content: 'summary_large_image',
      },
    },
    {
      tagName: 'meta',
      attributes: {
        name: 'twitter:image',
        content: `${siteUrl}${baseUrl}img/social-card.svg`,
      },
    },
    {
      tagName: 'script',
      attributes: { type: 'application/ld+json' },
      innerHTML: JSON.stringify({
        '@context': 'https://schema.org',
        '@type': 'WebSite',
        name: 'WIN31-docs',
        url: `${siteUrl}${baseUrl}`,
        description:
          'Generated API reference for the historic Windows 3.1 and DOS source tree in this repository.',
      }),
    },
  ],

  themeConfig: {
    // Announcement-free, accessible defaults (docs-only mode).
    metadata: [
      {
        name: 'description',
        content:
          'Complete API reference for the historic Windows 3.1 and DOS source tree: every documented function with signature, full source, callers and callees.',
      },
    ],
    colorMode: {
      defaultMode: 'light',
      respectPrefersColorScheme: true,
    },
    navbar: {
      title: 'WIN31-docs',
      logo: {
        alt: 'WIN31-docs logo',
        src: 'img/logo.svg',
      },
      items: [
        { to: '/', label: 'Introduction', position: 'left' },
        { to: '/getting-started', label: 'Getting started', position: 'left' },
        { to: '/architecture', label: 'Architecture', position: 'left' },
        { to: '/a-z-index', label: 'A–Z index', position: 'left' },
        { to: '/coverage', label: 'Coverage', position: 'left' },
        {
          href: 'https://github.com/havaianasdestruido/WIN31-docs',
          label: 'GitHub',
          position: 'right',
        },
      ],
    },
    footer: {
      style: 'dark',
      links: [
        {
          title: 'Reference',
          items: [
            { label: 'Introduction', to: '/' },
            { label: 'Architecture', to: '/architecture' },
            { label: 'A–Z function index', to: '/a-z-index' },
            { label: 'Coverage report', to: '/coverage' },
          ],
        },
        {
          title: 'Modules',
          items: [
            { label: 'CALC module', to: '/modules/calc' },
            { label: 'CALENDAR module', to: '/modules/calendar' },
          ],
        },
        {
          title: 'Source',
          items: [
            {
              label: 'Repository on GitHub',
              href: 'https://github.com/havaianasdestruido/WIN31-docs',
            },
          ],
        },
      ],
      copyright: `Generated documentation for the historic Windows 3.1 source tree. Built with Docusaurus.`,
    },
    prism: {
      theme: require('prism-react-renderer').themes.github,
      darkTheme: require('prism-react-renderer').themes.dracula,
      additionalLanguages: ['c', 'cpp', 'nasm'],
    },
    tableOfContents: {
      minHeadingLevel: 2,
      maxHeadingLevel: 4,
    },
  } satisfies Preset.ThemeConfig,
};

export default config;
