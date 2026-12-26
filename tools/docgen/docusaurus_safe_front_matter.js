// Docusaurus 3.10's stringify-object emits single-quoted JavaScript strings
// without escaping backslashes. Source comments can contain values such as
// \033 or \n; emitting those literally makes webpack parse an invalid escape.
// Replace only the serializer with a recursive JSON-safe equivalent. The MDX
// and parsed front-matter values remain unchanged.
const path = require('path');
const {createRequire} = require('module');

const siteRequire = createRequire(path.join(process.cwd(), 'package.json'));
const serializerPath = siteRequire.resolve('stringify-object');
const originalStringify = siteRequire('stringify-object');

function jsonString(value) {
  return JSON.stringify(value)
    .replace(/\u2028/g, '\\u2028')
    .replace(/\u2029/g, '\\u2029');
}

function safeStringify(value) {
  if (typeof value === 'string') return jsonString(value);
  if (Array.isArray(value)) return `[${value.map(safeStringify).join(',')}]`;
  if (value && typeof value === 'object' && Object.getPrototypeOf(value) === Object.prototype) {
    return `{${Object.keys(value).map((key) => `${jsonString(key)}:${safeStringify(value[key])}`).join(',')}}`;
  }
  return originalStringify(value);
}

siteRequire.cache[serializerPath].exports = safeStringify;
