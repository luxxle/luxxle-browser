import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export function versionParts(version, count = 4) {
  assert.equal(typeof version, 'string', 'Version must be a string');
  const parts = version.split('.');
  assert.equal(parts.length, count, 'Wrong number of version components');
  assert(parts.every(part => /^(0|[1-9][0-9]*)$/.test(part) && Number(part) <= 65535),
    'Version components must be canonical unsigned 16-bit integers');
  assert(Number(parts[0]) > 0, 'Version major must be positive');
  return parts.map(Number);
}

export function versionFor(chromiumMajor, productSuffix) {
  versionParts(productSuffix, 3);
  const version = `${chromiumMajor}.${productSuffix}`;
  versionParts(version);
  return version;
}

export function parseVersionFile(text) {
  const match = text.replace(/\r\n/g, '\n').match(
    /^MAJOR=(\d+)\nMINOR=(\d+)\nBUILD=(\d+)\nPATCH=(\d+)\n$/);
  assert(match, 'Unexpected chrome/VERSION format');
  const version = match.slice(1).join('.');
  versionParts(version);
  return version;
}

export function validateReleaseIdentity(record, braveVersion, chromiumVersion) {
  assert.deepEqual(Object.keys(record).sort(),
    ['schemaVersion', 'productVersion', 'previousProductVersion', 'upstream'].sort());
  assert.equal(record.schemaVersion, 1, 'Unsupported release identity schema');
  assert.deepEqual(Object.keys(record.upstream).sort(), ['brave', 'chromium']);
  versionParts(record.upstream.brave, 3);
  const chromium = versionParts(record.upstream.chromium);
  assert.equal(record.upstream.brave, braveVersion, 'Pinned Brave baseline changed');
  assert.equal(record.upstream.chromium, chromiumVersion, 'Pinned Chromium baseline changed');
  const next = versionParts(record.productVersion);
  const previous = versionParts(record.previousProductVersion);
  assert.equal(next[0], chromium[0], 'Product milestone differs from Chromium');
  const difference = next.findIndex((part, index) => part !== previous[index]);
  assert(difference >= 0 && next[difference] > previous[difference],
    'Product version must increase for upgrade QA');
  return record;
}

export function readReleaseIdentity(src, {requireProductVersion = true} = {}) {
  const read = name => fs.readFileSync(path.join(src, name), 'utf8');
  const record = validateReleaseIdentity(JSON.parse(read('luxxle/windows_release.json')),
    JSON.parse(read('brave/package.json')).version, parseVersionFile(read('chrome/VERSION.chromium')));
  const current = parseVersionFile(read('chrome/VERSION'));
  if (requireProductVersion) {
    assert.equal(current, record.productVersion, 'Native product version differs from release identity');
  } else {
    assert([record.previousProductVersion, record.productVersion,
      record.upstream.chromium].includes(current),
      'Unexpected native version; refusing to replace it');
  }
  return record;
}
