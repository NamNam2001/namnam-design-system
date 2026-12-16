import { chromium } from 'playwright-core';
import assert from 'node:assert/strict';
const browser = await chromium.launch({ channel: process.env.NN_BROWSER_CHANNEL || 'chrome' });
const errors = [];
let checks = 0;
try {
  const page = await browser.newPage({ viewport: { width: 1400, height: 950 } });
  page.on('pageerror', (e) => errors.push(e.message));
  page.on('console', (msg) => {
    if (msg.type() === 'error' && !/net::ERR|Failed to load resource/.test(msg.text())) errors.push(msg.text());
  });
  for (const theme of ['dark', 'light'])
    for (const locale of ['en', 'vi']) {
      await page.goto(
        new URL(
          '../../design/screens/chatbot.html?platform=embedded-4in3&theme=' + theme + '&locale=' + locale,
          import.meta.url,
        ).href,
        { timeout: 180000 },
      );
      await page.evaluate(() => document.fonts.ready);
      const labels = await page.locator('#scenes button').allTextContents();
      assert.ok(labels.length >= 35);
      for (const name of labels) {
        const problems = await page.evaluate((name) => {
          window.chatDemo.scene(name);
          const s = window.chatDemo.state,
            root = document.querySelector('#panel');
          const a = DS.audit().map((f) => f.el + ' ' + f.detail);
          const check = (test, what) => {
            if (!test) a.push(what);
          };
          check(root.clientWidth === 800 && root.clientHeight === 480, 'native dimensions');
          for (const node of root.querySelectorAll(
            '.bot-page,.bot-layout,.bot-row,.bot-stack,.bot-scroll,.nn-nav-rail__label,.nn-status-bar__label',
          )) {
            if (
              node.scrollWidth > node.clientWidth + 1 ||
              (!node.classList.contains('bot-scroll') && node.scrollHeight > node.clientHeight + 1)
            )
              a.push(
                node.className +
                  ' overflow ' +
                  node.scrollWidth +
                  'x' +
                  node.scrollHeight +
                  ' / ' +
                  node.clientWidth +
                  'x' +
                  node.clientHeight,
              );
          }
          check(!!root.querySelector('[data-screen="' + s.route + '"]'), 'route');
          const rail = [...root.querySelectorAll('.nn-nav-rail__item')];
          check(
            rail.length === 3 &&
              rail.every((n, i) => n.disabled === (Chatbot.locked(s) && !(i === 2 && Chatbot.canCancel(s)))),
            'rail lock',
          );
          check(
            !!root.querySelector('.nn-qr-code') ===
              (s.route === 'setup' && s.setup.phase === 'waiting' && s.setup.method === 'qr'),
            'QR lifecycle',
          );
          check(root.querySelectorAll('.nn-bubble').length === s.lines.length, 'message count');
          if (s.route === 'chat' || s.route === 'home')
            check(root.textContent.includes(NN.t('bot.' + Chatbot.voice(s))), 'assistant label');
          if (s.route === 'chat')
            check(!!root.querySelector('.bot-page .nn-button') === Chatbot.canStop(s), 'interrupt availability');
          if (s.route === 'settings')
            check(root.querySelectorAll('.nn-segmented__option').length === 2, 'language options');
          if (s.confirm) check(document.activeElement.textContent === NN.t('bot.cancel'), 'Cancel focus');
          if (name === 'Midnight') check(!root.textContent.includes(NN.num(18, 1) + ' °C'), 'stale forecast');
          if (name === 'Stale') check(root.textContent.includes('08:55'), 'last update');
          if (name === 'Stopping') check(root.querySelector('.bot-page .nn-button').disabled, 'repeat stop');
          if (name === 'Success') check(root.textContent.includes(NN.t('bot.continue')), 'continue');
          return a;
        }, name);
        checks++;
        if (problems.length) errors.push([theme, locale, name, problems]);
      }
      await page.evaluate(() => chatDemo.scene('Long transcript'));
      const scroll = await page.evaluate(() => {
        const log = document.getElementById('history');
        log.scrollTop = 30;
        const node = log.lastChild;
        chatDemo.dispatch('message', {
          session: 1,
          turn: 1,
          id: 15,
          role: 'you',
          rev: 2,
          text: 'final',
          final: true,
        });
        return [node === log.lastChild, log.scrollTop, log.lastChild.textContent.includes('final')];
      });
      assert.deepEqual(scroll, [true, 30, true]);
      await page.evaluate(() => chatDemo.scene('Settings'));
      await page.locator('.nn-list-item--interactive').click();
      await page.locator('dialog button').last().click();
      await page.locator('[data-screen=setup]').waitFor();
      const click = (label) => page.locator('#events').getByText(label, { exact: true }).click();
      await click('Ready');
      await page.locator('.nn-qr-code').waitFor();
      await page.locator('.bot-instructions button').click();
      assert.equal(await page.locator('.nn-qr-code').count(), 0);
      await click('Ready');
      await click('Joining');
      await click('Saving');
      await click('Joined');
      await page.locator('.bot-page .nn-button').click();
      assert.equal(await page.evaluate(() => chatDemo.state.route), 'settings');
      await page.locator('.nn-segmented__option[aria-checked=false]').click();
      assert.equal(await page.evaluate(() => chatDemo.state.locale), locale);
      await click('Accept');
      assert.notEqual(await page.evaluate(() => chatDemo.state.locale), locale);
    }
} finally {
  await browser.close();
}
assert.deepEqual(errors, []);
console.log(
  'ok   chatbot: ' + checks + ' screen states, dialog, scrolling, method switch, join and language confirmation',
);
