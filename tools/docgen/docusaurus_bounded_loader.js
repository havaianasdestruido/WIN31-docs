// Bound Docusaurus's docs metadata loader for large generated sites.
// Docusaurus 3.10.2 otherwise reads every MDX body concurrently and retains
// those strings through its Promise.all metadata pipeline.  Generated pages
// have explicit title/description front matter, so only that block is needed
// for route metadata; webpack still reads the complete body from disk.
const path = require('path');
const {createRequire} = require('module');

const siteRequire = createRequire(path.join(process.cwd(), 'package.json'));
const docs = siteRequire('@docusaurus/plugin-content-docs/lib/docs.js');
const utils = siteRequire('@docusaurus/utils');
const originalReadDocFile = docs.readDocFile;
const debug = process.env.DOCUSAURUS_BOUNDED_LOADER_DEBUG === '1';

docs.readVersionDocs = async function boundedReadVersionDocs(versionMetadata, options) {
  const sources = await utils.Globby(options.include, {
    cwd: versionMetadata.contentPath,
    ignore: options.exclude,
  });
  if (debug) console.error(`BOUNDED_DOCS_SOURCES ${sources.length}`);

  // loadVersionDocsBase expects an array-like object with length and map(), then
  // passes the mapped promises to Promise.all.  Chain the work so only one
  // complete MDX body is alive at a time while retaining all metadata.
  return {
    length: sources.length,
    map(callback) {
      let chain = Promise.resolve();
      let index = 0;
      return sources.map((source) => {
        const promise = chain.then(async () => {
          const docFile = await originalReadDocFile(versionMetadata, source);
          const content = docFile.content;
          const frontMatter = content.match(/^(?:\uFEFF)?---\r?\n[\s\S]*?\r?\n---(?:\r?\n|$)/);
          // Fall back to a bounded prefix for non-generated Markdown which does
          // not have the explicit metadata assumed by this pipeline.
          docFile.content = frontMatter ? frontMatter[0] : content.slice(0, 4096);
          try {
            const result = await callback(docFile);
            if (debug && index % 10000 === 0) {
              console.error(`BOUNDED_DOCS_PROGRESS ${index} ${source}`);
            }
            index++;
            return result;
          } finally {
            docFile.content = '';
          }
        });
        chain = promise.then(() => undefined, () => undefined);
        return promise;
      });
    },
  };
};
