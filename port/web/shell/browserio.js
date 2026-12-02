// deburn3 browser build (tools/webdata.py --js-library): synchronous HTTP for the game's own threads.
// The game's main() runs on a Web Worker (PROXY_TO_PTHREAD), where a synchronous XMLHttpRequest with an arraybuffer
// response is allowed; port/web/platform/browserfs.cpp caches blocks and calls these. The static constructors (the
// data image read of port/platform/xbedata.cpp, the saves load) run on the page's main thread first, where an
// arraybuffer response to a synchronous request is refused: there the body is read as text with the
// x-user-defined charset (one char per byte). Under Node.js b3_is_browser() is 0 and nothing else here is called.
// URLs are relative to the script, which sits in the site folder next to game/.
mergeInto(LibraryManager.library, {
  b3_is_browser: function () {
    return (typeof process === 'object' && process.versions && process.versions.node) ? 0 : 1;
  },

  $b3Url__deps: ['$UTF8ToString'],
  $b3Url: function (p) {
    return new URL(UTF8ToString(p), self.location.href).href;
  },

  // one synchronous request: returns {status, bytes (Uint8Array or null), range (Content-Range header)}
  $b3Xhr: function (method, url, range, body) {
    var x = new XMLHttpRequest();
    x.open(method, url, false);
    if (range) x.setRequestHeader('Range', range);
    var worker = typeof WorkerGlobalScope !== 'undefined' && self instanceof WorkerGlobalScope;
    if (worker) x.responseType = 'arraybuffer';
    else x.overrideMimeType('text/plain; charset=x-user-defined');
    x.send(body || null);
    var bytes = null;
    if (method === 'GET' && x.status >= 200 && x.status < 300) {
      if (worker) {
        bytes = new Uint8Array(x.response);
      } else {
        var s = x.responseText, n = s.length;
        bytes = new Uint8Array(n);
        for (var i = 0; i < n; i++) bytes[i] = s.charCodeAt(i) & 0xFF;
      }
    }
    return { status: x.status, bytes: bytes, range: x.getResponseHeader('Content-Range') || '' };
  },

  // total size of the file in bytes (a one-byte range request, Content-Range), -1 on failure
  b3_http_size__deps: ['$b3Url', '$b3Xhr', '$UTF8ToString'],
  b3_http_size: function (urlp) {
    try {
      var r = b3Xhr('GET', b3Url(urlp), 'bytes=0-0');
      if (r.status == 206) {
        var m = /\/(\d+)\s*$/.exec(r.range);
        return m ? Number(m[1]) : -1;
      }
      if (r.status == 200) return r.bytes.length;
      err('b3_http_size: ' + UTF8ToString(urlp) + ' answered ' + r.status);
    } catch (e) {
      err('b3_http_size: ' + e);
    }
    return -1;
  },

  // n bytes at `off` into dest; returns the bytes read (a 200 answer to a ranged request is refused), -1 on failure
  b3_http_range__deps: ['$b3Url', '$b3Xhr'],
  b3_http_range: function (urlp, off, n, dest) {
    try {
      var r = b3Xhr('GET', b3Url(urlp), 'bytes=' + off + '-' + (off + n - 1));
      if (r.status != 206 && !(r.status == 200 && off == 0)) return -1;
      var a = r.bytes;
      if (a.length > n) a = a.subarray(0, n);
      HEAPU8.set(a, dest);
      return a.length;
    } catch (e) {
      err('b3_http_range: ' + e);
      return -1;
    }
  },

  // the whole resource into dest (at most cap bytes); returns its length, -1 on failure / 404, -2 if it does not fit
  b3_http_get__deps: ['$b3Url', '$b3Xhr'],
  b3_http_get: function (urlp, dest, cap) {
    try {
      var r = b3Xhr('GET', b3Url(urlp), null);
      if (r.status != 200) return -1;
      if (r.bytes.length > cap) return -2;
      HEAPU8.set(r.bytes, dest);
      return r.bytes.length;
    } catch (e) {
      return -1;
    }
  },

  // The save fallback (a server without serve.py's endpoints): the page's Origin Private File System. Files are kept
  // under the directory "b3saves" with the save path's own folders; index.html reads them before the game starts and
  // writes them into the in-memory file system, and offers Export / Import. Writes are asynchronous (one chain per
  // path: a sync access handle is exclusive); the game does not wait for them.
  $b3Opfs: { on: false, chains: {} },
  $b3OpfsRun__deps: ['$b3Opfs'],
  $b3OpfsRun: function (path, fn) {
    var chains = b3Opfs.chains;
    var prev = chains[path] || Promise.resolve();
    var say = function (t) { try { (typeof err === 'function' ? err : console.log)(t); } catch (e) { console.log(t); } };
    chains[path] = prev.then(fn).then(function () { say('saves: OPFS wrote ' + path); })
                       .catch(function (e) { say('saves: OPFS ' + path + ' failed: ' + e); });
  },
  $b3OpfsDir__deps: ['$b3Opfs'],
  $b3OpfsDir: async function (path, create) {
    var d = await navigator.storage.getDirectory();
    d = await d.getDirectoryHandle('b3saves', { create: true });
    var parts = path.split('/');
    for (var i = 0; i < parts.length - 1; i++) d = await d.getDirectoryHandle(parts[i], { create: create });
    return [d, parts[parts.length - 1]];
  },

  // PUT n bytes; returns the HTTP status (0 on failure), 204 when stored in OPFS instead. The game's thread never
  // returns to its event loop, so the OPFS promises run on the page's main thread: b3_opfs_put / b3_opfs_del are
  // proxied (sync: the bytes are copied before the call returns, the write finishes later).
  b3_http_put__deps: ['$b3Url', '$b3Xhr', '$b3Opfs', 'b3_opfs_put'],
  b3_http_put: function (urlp, src, n) {
    if (!b3Opfs.on) {
      try {
        var st = b3Xhr('PUT', b3Url(urlp), null, HEAPU8.slice(src, src + n)).status;
        if (st == 200 || st == 201 || st == 204) return 200;
      } catch (e) { }
      b3Opfs.on = true;   // no endpoint: from now on the browser's storage
    }
    return _b3_opfs_put(urlp, src, n) ? 204 : 0;
  },

  b3_http_delete__deps: ['$b3Url', '$b3Xhr', '$b3Opfs', 'b3_opfs_del'],
  b3_http_delete: function (urlp) {
    if (!b3Opfs.on) {
      try {
        return b3Xhr('DELETE', b3Url(urlp), null).status;
      } catch (e) {
        return 0;
      }
    }
    return _b3_opfs_del(urlp) ? 204 : 0;
  },

  b3_opfs_put__proxy: 'sync',
  b3_opfs_put__sig: 'iii' + 'i',
  b3_opfs_put__deps: ['$b3OpfsRun', '$b3OpfsDir', '$UTF8ToString'],
  b3_opfs_put: function (urlp, src, n) {
    if (typeof navigator === 'undefined' || !navigator.storage || !navigator.storage.getDirectory) return 0;
    var path = UTF8ToString(urlp), body = HEAPU8.slice(src, src + n);
    b3OpfsRun(path, async function () {
      var r = await b3OpfsDir(path, true);
      var fh = await r[0].getFileHandle(r[1], { create: true });
      var w = await fh.createWritable();
      await w.write(body);
      await w.close();
    });
    return 1;
  },

  b3_opfs_del__proxy: 'sync',
  b3_opfs_del__sig: 'ii',
  b3_opfs_del__deps: ['$b3OpfsRun', '$b3OpfsDir', '$UTF8ToString'],
  b3_opfs_del: function (urlp) {
    if (typeof navigator === 'undefined' || !navigator.storage || !navigator.storage.getDirectory) return 0;
    var path = UTF8ToString(urlp);
    b3OpfsRun(path, async function () {
      var r = await b3OpfsDir(path, false);
      await r[0].removeEntry(r[1]);
    });
    return 1;
  },
});
