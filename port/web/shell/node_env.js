// deburn3 web build (tools/webdata.py --pre-js): under Node.js the game reads the host's environment (B3_* settings,
// as the native exe does); Emscripten's own ENV starts with a few fixed values only.
Module['preRun'] = Module['preRun'] || [];
Module['preRun'].push(function () {
  if (typeof process === 'object' && process.env) {
    for (var k in process.env) {
      ENV[k] = process.env[k];
    }
  }
});
