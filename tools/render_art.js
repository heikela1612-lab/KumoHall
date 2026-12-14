// Renders light.svg / dark.svg / mask.svg (from make_art.py) to PNG with Chromium.
// usage: node render_art.js <svgdir>
const { chromium } = require('playwright');
const path = require('path');

(async () => {
  const dir = path.resolve(process.argv[2] || '.');
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1280, height: 960 }, deviceScaleFactor: 1 });
  for (const name of ['light', 'dark', 'mask']) {
    await page.goto('file://' + path.join(dir, name + '.svg'));
    await page.waitForTimeout(300);
    await page.screenshot({ path: path.join(dir, name + '.png'), omitBackground: name === 'mask' });
  }
  await browser.close();
})();
