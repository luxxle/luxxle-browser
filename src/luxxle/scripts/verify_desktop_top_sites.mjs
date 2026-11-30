import assert from 'node:assert/strict';
import {mkdtempDisposable} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {pathToFileURL} from 'node:url';
import {DatabaseSync} from 'node:sqlite';
const {chromium} = await import(pathToFileURL(process.env.LUXXLE_PLAYWRIGHT_MODULE));
const [exe, mode = 'fixed'] = process.argv.slice(2);
assert.ok(
  exe && ['baseline', 'fixed'].includes(mode),
  'Pass the browser executable and optionally baseline to reproduce .62',
);
const sites = [1, 2, 3, 4].map((i) => ({
  title: 'Example ' + i,
  url: 'http://shortcut-' + i + '.test/',
}));
const favorite = 'Saved separately';
const link = (p, url) => p.locator('.siteItem .topSite[href="' + url + '"]');
async function useProfile(path, fn) {
  const ctx = await chromium.launchPersistentContext(path, {
    executablePath: exe,
    headless: true,
    chromiumSandbox: true,
    args: ['--no-first-run', '--no-default-browser-check', '--enable-features=BraveOrigin'],
  });
  try {
    const page = ctx.pages()[0];
    page.setDefaultTimeout(12000);
    await page.goto('luxxle://newtab/');
    await page.getByRole('button', {name: 'Favorite sites options'}).waitFor();
    await fn(page, ctx);
  } finally {
    await ctx.close();
  }
}
async function chooseList(p, label) {
  await p.getByRole('button', {name: 'Favorite sites options'}).click();
  const switcher = p.getByRole('menuitem', {name: label, exact: true});
  await switcher.click();
}
async function seedSites(path) {
  await useProfile(path, async (p, ctx) => {
    await p.getByRole('button', {name: 'Add favorite', exact: true}).click();
    const dialog = p.getByRole('dialog');
    await dialog.getByLabel('Name', {exact: true}).fill(favorite);
    await dialog.getByLabel('Address', {exact: true}).fill(sites[0].url);
    await dialog.getByRole('button', {name: 'Add favorite'}).click();
    await p.getByRole('link', {name: favorite, exact: true}).waitFor();
    await chooseList(p, 'Show frequently visited');
    await ctx.route(/^http:\/\/shortcut-[1-4]\.test\//, (route) =>
      route.fulfill({status: 200, contentType: 'text/html', body: '<title>Fixture visit</title>'}),
    );
    for (const site of sites) {
      await p.goto(site.url);
    }
  });
  const db = new DatabaseSync(join(path, 'Default', 'Top Sites'));
  try {
    db.exec('BEGIN; DELETE FROM top_sites');
    const add = db.prepare('INSERT INTO top_sites(url,url_rank,title) VALUES(?,?,?)');
    sites.forEach((site, i) => add.run(site.url, i, site.title));
    db.exec('COMMIT');
  } finally {
    db.close();
  }
}
await using temporaryProfile = await mkdtempDisposable(join(tmpdir(), 'luxxle-four-sites-'));
const profile = temporaryProfile.path;
await seedSites(profile);
await useProfile(profile, async (p) => {
  await link(p, sites[3].url).waitFor();
  assert.equal(await p.locator('.siteItem').count(), 4);
  await link(p, sites[0].url).click({button: 'right'});
  if (mode === 'baseline') {
    assert.equal(await p.locator('.siteItem .siteOptions').count(), 0);
    assert.equal(await p.getByRole('menuitem', {name: 'Remove from top sites'}).count(), 0);
    console.log('Reproduced four frequent tiles with no per-tile options on the public build');
    return;
  }
  await p.getByRole('menuitem', {name: 'Remove from top sites'}).click();
  await link(p, sites[0].url).waitFor({state: 'detached'});
  assert.equal(await p.locator('.siteItem').count(), 3);
  for (const site of sites.slice(1)) await link(p, site.url).waitFor();
  await p.reload();
  await link(p, sites[1].url).hover();
  await p.getByRole('button', {name: 'Options for ' + sites[1].title}).click();
  await p.getByRole('menuitem', {name: 'Remove from top sites'}).click();
  await link(p, sites[1].url).waitFor({state: 'detached'});
  await chooseList(p, 'Show favorites');
  const saved = p.getByRole('link', {name: favorite, exact: true});
  await saved.waitFor();
  await saved.click({button: 'right'});
  await p.getByRole('menuitem', {name: 'Remove favorite'}).click();
  await saved.waitFor({state: 'detached'});
  await chooseList(p, 'Show frequently visited');
  await link(p, sites[2].url).waitFor();
});
if (mode === 'fixed') {
  await useProfile(profile, async (p) => {
    await link(p, sites[2].url).waitFor();
    assert.deepEqual(
      (await p.locator('.siteItem a').evaluateAll((a) => a.map((x) => x.href))).sort(),
      sites.slice(2).map((s) => s.url),
    );
    await chooseList(p, 'Show favorites');
    await p.getByRole('button', {name: 'Add favorite', exact: true}).waitFor();
    assert.equal(await p.getByRole('link', {name: favorite}).count(), 0);
  });
  const history = new DatabaseSync(join(profile, 'Default', 'History'), {readOnly: true});
  try {
    for (const site of sites)
      assert.ok(
        history.prepare('SELECT visit_count FROM urls WHERE url=?').get(site.url)?.visit_count > 0,
      );
  } finally {
    history.close();
  }
  console.log(
    'Passed right-click and hover menus, independent saved favorite, restart persistence and all four history records',
  );
}
