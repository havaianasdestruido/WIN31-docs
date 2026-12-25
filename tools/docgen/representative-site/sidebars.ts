import type {SidebarsConfig} from '@docusaurus/plugin-content-docs';

const sidebars: SidebarsConfig = {
  mainSidebar: [
    'index',
    'getting-started',
    'architecture',
    'a-z',
    'coverage',
    {type: 'category', label: 'Indexes', items: ['files', 'modules']},
  ],
};

export default sidebars;
