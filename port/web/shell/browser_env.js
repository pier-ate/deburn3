// deburn3 browser build (tools/webdata.py --pre-js, browser link): the game's settings from the page.
// The disc image is game/deburn3-assets.xiso next to the page (tools/webpack_game.py; port/web/platform/browserfs.cpp
// reads it over HTTP). Any page URL parameter named B3_* becomes an environment variable of the game
// (index.html?B3_HTTPLOG=1&B3_RES_SCALE=1), as the native build's environment does.
Module['preRun'] = Module['preRun'] || [];
Module['preRun'].push(function () {
  ENV['B3_ISO'] = 'game/deburn3-assets.xiso';
  ENV['B3_NOMESSAGEBOX'] = '1';
  if (typeof location === 'object' && location.search) {
    new URLSearchParams(location.search).forEach(function (v, k) {
      if (k.indexOf('B3_') === 0) ENV[k] = v;
    });
  }
});
