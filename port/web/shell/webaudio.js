// deburn3 browser build (tools/webdata.py --js-library): Web Audio output for the mixer (port/audio/mixer.cpp).
// The mixer thread (port/web/platform/webaudio.cpp) writes 48 kHz float stereo into a ring in the wasm memory (a
// SharedArrayBuffer); an AudioWorkletProcessor on the audio rendering thread reads it. No wasm runs in the worklet and
// nothing is copied through postMessage except the one start message. The AudioContext is created suspended (autoplay
// rule) and resumed by the page on the first user gesture (index.html: window.b3AudioResume). The control block
// (Int32 view at `ctl`, byte offsets):
//   [0] write index (frames, wraps at 2^32; the mixer thread writes)   [1] read index (the worklet writes)
//   [2] underruns (blocks the worklet had to fill with silence after it had played)   [5] blocks processed
//   [6] smallest ring fill seen at a block start (frames)   [7] first process() call seen
//   f64 at byte 64: [0] sum of the fill at block starts (frames)  [1] blocks counted  [2] peak |sample|
//                   [3] blocks with any non-zero sample  [4] sum of squares of all samples  [5] samples
// Under Node (no window) these functions answer 0.
mergeInto(LibraryManager.library, {
  b3_web_audio_start__proxy: 'sync',
  b3_web_audio_start__sig: 'iiiii',
  b3_web_audio_start: function (ctl, ring, frames, rate) {
    if (typeof window === 'undefined' || !(window.AudioContext || window.webkitAudioContext) ||
        typeof AudioWorkletNode === 'undefined') {
      console.log('audio: no AudioContext / AudioWorklet in this browser');
      return 0;
    }
    var Ctx = window.AudioContext || window.webkitAudioContext;
    var ctx;
    try {
      ctx = new Ctx({ sampleRate: rate, latencyHint: 'interactive' });
    } catch (e) {
      ctx = new Ctx({ latencyHint: 'interactive' });
    }
    var A = { ctx: ctx, ctl: ctl, ring: ring, frames: frames, buf: HEAP8.buffer, node: null, started: false };
    window.b3Audio = A;
    var src = '(' + function () {
      class B3Mixer extends AudioWorkletProcessor {
        constructor() {
          super();
          this.ok = false;
          this.primed = false;
          this.port.onmessage = (e) => {
            var d = e.data;
            this.c = new Int32Array(d.buf, d.ctl, 16);
            this.f = new Float64Array(d.buf, d.ctl + 64, 8);
            this.ring = new Float32Array(d.buf, d.ring, d.frames * 2);
            this.mask = d.frames - 1;
            this.ok = true;
          };
        }
        process(inputs, outputs) {
          var out = outputs[0], L = out[0], R = out[1], n = L.length;
          if (!this.ok) return true;
          var c = this.c, f = this.f, ring = this.ring, mask = this.mask;
          Atomics.add(c, 5, 1);
          Atomics.store(c, 7, 1);
          var w = Atomics.load(c, 0) >>> 0, r = Atomics.load(c, 1) >>> 0;
          var avail = (w - r) >>> 0;
          if (avail > mask + 1) avail = 0;   // the producer reset the ring under us
          if (avail < n) {
            if (this.primed) Atomics.add(c, 2, 1);
            for (var i = 0; i < n; i++) { L[i] = 0; if (R) R[i] = 0; }
            return true;
          }
          this.primed = true;
          var s = Atomics.load(c, 6);
          if (s === 0 || avail < s) Atomics.store(c, 6, avail);
          f[0] += avail; f[1] += 1;
          var peak = 0, sq = 0;
          for (var i = 0; i < n; i++) {
            var k = ((r + i) & mask) * 2, a = ring[k], b = ring[k + 1];
            L[i] = a; if (R) R[i] = b;
            var m = Math.abs(a) > Math.abs(b) ? Math.abs(a) : Math.abs(b);
            if (m > peak) peak = m;
            sq += a * a + b * b;
          }
          if (peak > f[2]) f[2] = peak;
          if (peak > 0) f[3] += 1;
          f[4] += sq; f[5] += 2 * n;
          Atomics.store(c, 1, ((r + n) >>> 0) | 0);
          return true;
        }
      }
      registerProcessor('b3-mixer', B3Mixer);
    }.toString() + ')()';
    var url = URL.createObjectURL(new Blob([src], { type: 'text/javascript' }));
    ctx.audioWorklet.addModule(url).then(function () {
      var node = new AudioWorkletNode(ctx, 'b3-mixer', { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
      node.port.postMessage({ buf: A.buf, ctl: ctl, ring: ring, frames: frames });
      node.connect(ctx.destination);
      A.node = node;
      A.started = true;
      console.log('audio: worklet ready, context ' + ctx.state + ', ' + ctx.sampleRate + ' Hz, base latency ' +
                  (ctx.baseLatency * 1000).toFixed(1) + ' ms');
      if (window.b3AudioReady) window.b3AudioReady();
    }).catch(function (e) { console.log('audio: worklet failed: ' + e); });
    return 1;
  },
});
