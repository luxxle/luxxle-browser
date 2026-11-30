import assert from 'node:assert/strict';
import {mkdir, mkdtemp} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {pathToFileURL} from 'node:url';

const [, , previousExe, candidateExe, playwright, screenshots] = process.argv;
assert.ok(previousExe && candidateExe,
  'Usage: node test_ntp_sites_upgrade.mjs OLD_EXE NEW_EXE [PLAYWRIGHT_MODULE] [ARTIFACTS]');
const {chromium} = await import(playwright ? pathToFileURL(playwright).href : 'playwright-core');
const profile = await mkdtemp(join(tmpdir(), 'Luxxle-newtab-upgrade-'));
const savedSites = JSON.stringify([{title: 'My recipe book', url: 'https://recipes.example/'}]);

async function withBrowser(executablePath, verify) {
  const context = await chromium.launchPersistentContext(profile, {
    executablePath, headless: true,
    args: ['--no-first-run', '--no-default-browser-check', '--enable-features=BraveOrigin'],
  });
  try {
    const page = await context.newPage();
    await page.goto('luxxle://newtab/');
    await verify(page);
  } finally {
    await context.close();
  }
}

async function verifyWordmark(page, theme) {
  await page.emulateMedia({colorScheme: theme});
  const suffix = theme === 'dark' ? 'ffffff.svg' : '252525.svg';
  for (const selector of ['.logoContainer', '.titleContainer']) {
    const mark = page.locator('.mainSection ' + selector);
    const img = mark.locator('img');
    await page.waitForFunction(({selector, suffix}) => {
      const image = document.querySelector('.mainSection ' + selector + ' img');
      return image?.currentSrc.endsWith(suffix) && image.complete && image.naturalWidth > 0;
    }, {selector, suffix}, {timeout: 4000});
    const url = await img.evaluate(image => new URL(image.currentSrc).origin);
    assert.equal(url, await page.evaluate(() => location.origin));

    const clip = await mark.boundingBox();
    assert.ok(clip?.width > 24 && clip.height > 16);
    const visible = await page.screenshot({clip, scale: 'css'});
    await mark.evaluate(el => { el.style.visibility = 'hidden'; });
    let background;
    try {
      background = await page.screenshot({clip, scale: 'css'});
    } finally {
      await mark.evaluate(el => { el.style.removeProperty('visibility'); });
    }
    // A replaced container can hide a decoded image. Verify ink in the actual browser frame.
    const ink = await page.evaluate(async ({visible, background, theme}) => {
      async function pixels(png) {
        const image = new Image();
        image.src = 'data:image/png;base64,' + png;
        await image.decode();
        const canvas = document.createElement('canvas');
        canvas.width = image.width;
        canvas.height = image.height;
        const ctx = canvas.getContext('2d');
        ctx.drawImage(image, 0, 0);
        return ctx.getImageData(0, 0, canvas.width, canvas.height).data;
      }
      const [shown, hidden] = await Promise.all([pixels(visible), pixels(background)]);
      let count = 0;
      for (let i = 0; i < shown.length; i += 4) {
        const correctColor = theme === 'dark'
          ? Math.min(shown[i], shown[i+1], shown[i+2]) > 220
          : Math.max(shown[i], shown[i+1], shown[i+2]) < 65;
        if (correctColor && Math.abs(shown[i] - hidden[i]) > 50) count++;
      }
      return count / (shown.length / 4);
    }, {visible: visible.toString('base64'), background: background.toString('base64'), theme});
    assert.ok(ink > 0.08, selector + ' has insufficient visible ' + theme + '-theme ink: ' + ink);
  }
}

await withBrowser(previousExe, async page => {
  await page.evaluate(sites => {
    localStorage.setItem('customTopSites', sites);
    localStorage.setItem('showTopSites', 'true');
  }, savedSites);
});
await withBrowser(candidateExe, async page => {
  const launcher = page.locator('.indexHeaderNeo [data-search-panel=searchAppsPanel]');
  await launcher.waitFor();
  assert.equal(await page.locator('#pronounceLuxxle, .pronounceLuxxleAudioButtonIcon').count(), 0);
  assert.equal(await page.locator('#sitesMenu,#slideOutMenu').count(), 0);
  await page.locator('#topSitesWrapper').getByRole('button', {name: 'Favorite sites options'}).waitFor();
  assert.equal(await page.evaluate(() => localStorage.getItem('customTopSites')), savedSites);
  await launcher.focus();
  await page.keyboard.press('Enter');
  await page.locator('#searchAppsPanel[open]').waitFor();
  assert.equal(await page.locator('#searchAppsPanel .searchApp').count(), 15);
  await page.keyboard.press('Escape');
  assert.equal(await launcher.evaluate(button => document.activeElement === button), true);
  await page.context().setOffline(true);
  await page.reload();
  await launcher.waitFor();
  const originalSize = page.viewportSize();
  for (const width of [1240, 390]) {
    await page.setViewportSize({width, height: 800});
    for (const theme of ['dark', 'light']) await verifyWordmark(page, theme);
  }
  await page.setViewportSize(originalSize);
  console.log('PASS local logo and wordmark paint in both themes, offline, at desktop and narrow widths.');

  await launcher.click();
  await page.locator('#searchAppsPanel[open]').waitFor();
  if (screenshots) {
    await mkdir(screenshots, {recursive: true});
    await page.screenshot({path: join(screenshots, 'upgraded-offline-homepage.png')});
  }
});
console.log('PASS upgraded profile keeps saved site data, renders the production controls, and opens the app menu offline.');
