// Docusaurus starts client and server webpack compilers together.  On the
// large WIN31 site that doubles peak heap use even with parallelism=1.  Run the
// same compilers sequentially; each compiler and its plugins are unchanged.
const path = require('path');
const {createRequire} = require('module');

const siteRequire = createRequire(path.join(process.cwd(), 'package.json'));
const compiler = siteRequire('@docusaurus/bundler/lib/compiler.js');
const originalCompile = compiler.compile;
const debug = process.env.DOCUSAURUS_SEQUENTIAL_WEBPACK_DEBUG === '1';

compiler.compile = async function sequentialCompile({configs, currentBundler}) {
  for (const config of configs) {
    if (debug) {
      console.error(`SEQUENTIAL_WEBPACK ${config.name} devtool=${config.devtool} cache=${config.cache}`);
    }
    await originalCompile({configs: [config], currentBundler});
  }
};
