import type {Config} from '@docusaurus/types';

declare const require: (id: string) => any;

const {themes} = require('prism-react-renderer');
const lightCodeTheme = themes.github;
const darkCodeTheme = themes.dracula;

const config: Config = {
  title: 'Windows 3.1 Source Tree',
  tagline: 'Source-linked C, C++ and assembly documentation',
  favicon: 'img/favicon.svg',
  url: 'https://havaianasdestruido.github.io',
  baseUrl: '/WIN31-docs/',
  projectName: 'WIN31-docs',
  organizationName: 'havaianasdestruido',
  trailingSlash: true,
  i18n: {defaultLocale: 'en', locales: ['en']},
  onBrokenLinks: 'throw',
  onBrokenAnchors: 'throw',
  markdown: {format: 'mdx'},
  presets: [
    [
      'classic',
      {
        docs: {
          path: 'docs',
          routeBasePath: '/',
          sidebarPath: './sidebars.ts',
          showLastUpdateTime: false,
          lastVersion: 'current',
          versions: {current: {label: 'Windows 3.1 source'}},
        },
        blog: false,
        theme: {customCss: './src/css/custom.css'},
        sitemap: {changefreq: 'weekly', priority: 0.5},
      },
    ],
  ],
  plugins: [],
  themeConfig: {
    colorMode: {defaultMode: 'light', respectPrefersColorScheme: true},
    navbar: {
      title: 'WIN31 Source',
      items: [
        {to: '/getting-started', label: 'Getting started', position: 'left'},
        {to: '/architecture', label: 'Architecture', position: 'left'},
        {to: '/a-z', label: 'A–Z functions', position: 'left'},
        {to: '/coverage', label: 'Coverage', position: 'left'},
        {to: '/search', label: 'Search', position: 'right'},
        {href: 'https://github.com/havaianasdestruido/WIN31-docs', label: 'Source', position: 'right'},
      ],
    },
    footer: {
      links: [
        {label: 'Source repository', href: 'https://github.com/havaianasdestruido/WIN31-docs'},
        {label: 'Coverage report', to: '/coverage'},
      ],
      copyright: 'Generated deterministically from the repository source.',
    },
    prism: {
      theme: lightCodeTheme,
      darkTheme: darkCodeTheme,
      additionalLanguages: ['c', 'cpp', 'nasm'],
    },
    metadata: [
      {name: 'application-name', content: 'Windows 3.1 Source Tree'},
      {name: 'theme-color', content: '#102a43'},
    ],
  },
  headTags: [
    {tagName: 'meta', attributes: {property: 'og:site_name', content: 'Windows 3.1 Source Tree'}},
    {tagName: 'meta', attributes: {name: 'twitter:site', content: '@havaianasdestruido'}},
  ],
};

export default config;
