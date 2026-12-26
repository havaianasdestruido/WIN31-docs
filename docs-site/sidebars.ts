import type {SidebarsConfig} from '@docusaurus/plugin-content-docs';

const sidebars: SidebarsConfig = {
  docs: [
    'index',
    'getting-started',
    'architecture',
    'a-z',
    'coverage',
    {type: 'category', label: 'Functions and routines', items: ['functions']},
    {type: 'category', label: 'Source files', items: ['files']},
    {type: 'category', label: 'Modules', items: ['modules']},
  ],
};

export default sidebars;
