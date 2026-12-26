// Optional memory/time optimization for the merged static-site pipeline.
// The first batch performs a normal client+server build and supplies the
// global client manifest. Later batches need only the server bundle for SSG;
// their JavaScript is discarded by build_site.py during the final merge.
const path = require('path');
const {createRequire} = require('module');

const siteRequire = createRequire(path.join(process.cwd(), 'package.json'));
const compiler = siteRequire('@docusaurus/bundler/lib/compiler.js');
const originalCompile = compiler.compile;

compiler.compile = async function serverOnlyCompile({configs, currentBundler}) {
  if (process.env.DOCUSAURUS_SERVER_ONLY !== '1') {
    return originalCompile({configs, currentBundler});
  }
  const serverConfigs = configs.filter((config) => config.name === 'server');
  if (serverConfigs.length !== 1) {
    throw new Error(`Expected one server config, received ${configs.map((config) => config.name).join(', ')}`);
  }
  return originalCompile({configs: serverConfigs, currentBundler});
};

const ssgParams = siteRequire('@docusaurus/core/lib/ssg/ssgParams.js');
const originalCreateSSGParams = ssgParams.createSSGParams;
ssgParams.createSSGParams = async function shellManifestParams(args) {
  const manifest = process.env.DOCUSAURUS_SHELL_MANIFEST;
  if (manifest) {
    args = {...args, clientManifestPath: manifest};
  }
  return originalCreateSSGParams(args);
};
