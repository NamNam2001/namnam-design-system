/* The header of every app page: back, title, a slot for a search field, clock, Wi-Fi and quick controls. */
(function () {
  'use strict';

  /** status: the page's status bar element. slot: optional nodes that take the free room. */
  function create({ title, onBack, slot = [], status }) {
    return DS.el('header', { class: 'nn-app-header' },
      NN.button({ icon: 'arrow_back', ariaLabel: NN.t('back'), size: 'sm', variant: 'ghost', onClick: onBack }),
      DS.el('h2', { class: 'nn-app-header__title', text: title }),
      DS.el('div', { class: 'nn-app-header__slot' }, ...slot), status);
  }

  /** Clock, network and quick controls as one group. network: { icon, name, status }. */
  function status({ time, network, onControls }) {
    return NN.statusBar({ time, items: [{ id: 'link', ...network },
      { id: 'controls', icon: 'tune', name: NN.t('desk.controls'), onClick: onControls }] });
  }

  globalThis.NNAppHeader = { create, status };
})();
