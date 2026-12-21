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
            '.bot-page,.bot-row,.bot-stack,.bot-scroll,.nn-status-bar__label',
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
          const editing = ['name', 'secret', 'server'].includes(s.setup.phase) && !s.operation;
          const actions = [...root.querySelectorAll('.nn-desk__footer button')];
          check(!root.querySelector('.nn-nav-rail'), 'no assistant rail');
          check(actions.length === (s.route === 'setup' ? 0 : 4) &&
            actions.every(n => n.disabled === Chatbot.locked(s)), 'bottom navigation lock');
          check(!root.querySelector('.nn-qr-code'), 'standalone setup');
          check(!/namnam/i.test(root.textContent), 'product branding');
          check(!!root.querySelector('.nn-keyboard') === editing, 'keyboard lifecycle');
          if (name === 'Networks') check(root.querySelectorAll('.nn-list-item').length === 4, 'scan results');
          if (name === 'Speaking') check(root.textContent.includes('Assistant'), 'assistant brand');
          check(root.querySelectorAll('.nn-bubble').length === s.lines.length, 'message count');
          if (s.route === 'chat' || s.route === 'home')
            check(root.textContent.includes(NN.t('bot.' + Chatbot.voice(s))), 'assistant label');
          if (s.route === 'chat') {
            const log = root.querySelector('#history');
            const stop = root.querySelector('.bot-interrupt');
            check(!!stop === Chatbot.canStop(s), 'interrupt availability');
            check(parseFloat(getComputedStyle(log).paddingBottom) === 0, 'transcript has no bottom padding');
            const row = root.querySelector('.bot-voice-row').getBoundingClientRect();
            const footer = root.querySelector('.nn-desk__footer').getBoundingClientRect();
            check(Math.abs(log.getBoundingClientRect().bottom - footer.top) <= 1, 'transcript reaches navigation');
            if (stop) {
              const hit = stop.getBoundingClientRect();
              const pad = parseFloat(getComputedStyle(root).getPropertyValue('--nn-space-2xs'));
              check(Math.abs(hit.top - row.top - pad) <= 1 &&
                Math.abs(row.bottom - hit.bottom - pad) <= 1, 'interrupt centered in the token padded voice row');
            }
            if (stop && name === 'Long transcript') {
              log.scrollTop = log.scrollHeight;
              check(Math.abs(log.lastElementChild.getBoundingClientRect().bottom -
                log.getBoundingClientRect().bottom) <= 1, 'newest bubble reaches the transcript bottom');
            }
          }
          if (s.route === 'settings')
            check(root.querySelectorAll('.nn-segmented__option').length === 2, 'language options');
          if (s.confirm) check(document.activeElement.textContent === NN.t('bot.cancel'), 'Cancel focus');
          if (name === 'Midnight') check(!root.textContent.includes(NN.num(18, 1) + ' °C'), 'stale forecast');
          if (name === 'Stale') check(root.textContent.includes('08:55'), 'last update');
          if (name === 'Stopping') {
            const stop = root.querySelector('.bot-interrupt');
            check(stop.getAttribute('aria-busy') === 'true' &&
              stop.querySelector('.nn-button__label').textContent === NN.t('bot.stopping'), 'busy stop');
            const request = s.stop.id;
            stop.click();
            check(chatDemo.state.stop.id === request, 'repeat stop blocked');
          }
          if (name === 'Stop error') {
            const toast = root.querySelector('.bot-stop-toast[role="alert"]');
            check(toast?.textContent.includes(NN.t('bot.stopError')), 'stop error toast');
            if (toast) {
              const footer = root.querySelector('.nn-desk__footer').getBoundingClientRect();
              const gap = parseFloat(getComputedStyle(root).getPropertyValue('--nn-toast-margin'));
              check(Math.abs(footer.top - toast.getBoundingClientRect().bottom - gap) <= 1, 'toast clears navigation');
            }
            check(root.querySelector('.bot-interrupt')?.getAttribute('aria-busy') !== 'true', 'stop retry remains available');
          }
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
      const action = (key) => page.locator('#panel').getByRole('button', {
        name: new RegExp(key, 'i'),
      }).click();
      const label = (key) => page.evaluate((k) => NN.t('bot.' + k), key);
      const input = page.locator('#panel input');
      const key = (letter) => page.locator('.nn-keyboard').getByText(letter, { exact: true }).click();
      await click('Scan results');
      await action(await label('refresh'));
      await click('Scan results');
      await action(await label('advanced'));
      assert.equal(await input.inputValue(), 'wss://server.example/ws');
      await key('s');
      await action(await label('apply'));
      await click('Server saved');
      assert.equal(await page.evaluate(() => chatDemo.state.serverUrl), 'wss://server.example/wss');
      await action(await label('other'));
      await key('a');
      await action(await label('next'));
      assert.equal(await input.getAttribute('type'), 'password');
      await action(await label('cancel'));
      await page.locator('#panel .nn-list-item').first().click();
      assert.equal(await input.getAttribute('type'), 'password');
      await key('x');
      await page.locator('.nn-input__action').click();
      assert.equal(await input.getAttribute('type'), 'text');
      await click('Link lost');
      assert.equal(await input.inputValue(), 'x');
      await action(await label('connect'));
      await click('Wrong password');
      await action(await label('retry'));
      assert.equal(await input.inputValue(), '');
      await key('y');
      await page.locator('.nn-keyboard__key--primary').click();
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
  'ok   chatbot: ' + checks + ' screen states, dialog, scrolling, scan, touch entry, retry, join and language confirmation',
);
