import type {Config} from '@docusaurus/types';
import {themes} from 'prism-react-renderer';

const config: Config = {
  title: "WIN31 Representative Documentation",
  tagline: 'Deterministic documentation extracted from the WIN31 C and assembly sources',
  url: "https://havaianasdestruido.github.io",
  baseUrl: process.env.BASE_URL || "/WIN31-docs/",
  trailingSlash: true,
  onBrokenLinks: 'throw',
  onDuplicateRoutes: 'throw',
  favicon: 'img/favicon.svg',
  i18n: {defaultLocale: 'en', locales: ['en']},
  presets: [
    ['classic', {
      docs: {
        routeBasePath: '/',
        sidebarPath: './sidebars.ts',
        editUrl: "https://github.com/havaianasdestruido/WIN31-docs/edit/main/",
      },
      blog: false,
      theme: {customCss: './src/css/custom.css'},
    }],
  ],
  themeConfig: {
    image: 'img/social-card.svg',
    metadata: [
      {name: 'twitter:card', content: 'summary_large_image'},
      {property: 'og:site_name', content: "WIN31 Representative Documentation"},
    ],
    colorMode: {
      defaultMode: 'light',
      disableSwitch: false,
      respectPrefersColorScheme: true,
    },
    navbar: {
      title: "WIN31 Representative Documentation",
      items: [
        {to: '/getting-started', label: 'Getting started', position: 'left'},
        {to: '/architecture', label: 'Architecture', position: 'left'},
        {to: '/a-z', label: 'A–Z index', position: 'left'},
        {to: '/coverage', label: 'Coverage', position: 'left'},
        {to: '/search', label: 'Search', position: 'right'},
        {href: "https://github.com/havaianasdestruido/WIN31-docs", label: 'Source on GitHub', position: 'right'},
      ],
   },
    footer: {
      links: [
        {title: 'Documentation', items: [
          {label: 'Getting started', to: '/getting-started'},
          {label: 'A–Z index', to: '/a-z'},
          {label: 'Coverage', to: '/coverage'},
        ]},
        {title: 'Source', items: [
          {label: 'GitHub repository', href: "https://github.com/havaianasdestruido/WIN31-docs"},
        ]},
      ],
      copyright: 'Generated from source; original source files are unchanged.',
   },
    prism: {
      theme: themes.github,
      darkTheme: themes.dracula,
      additionalLanguages: ['c', 'cpp', 'nasm'],
   },
  },
};

export default config;
