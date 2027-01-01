"""Compares what two builds mix: plays a scene without graphics or loudspeakers, records the mixer's output ($B3_AUDIO_WAV) and compares
the recordings. The 32-bit build plays twice: what differs between its two runs is not the 64-bit build's doing.

usage: python port/x64/sound.py [SCENE]     default: race; -> build/port64/sound/<scene>/{a,a2,b}/mix.wav
"""
import concurrent.futures
import os
import struct
import sys

import numpy as np

import compare


def wav(path):
    """the samples as [frame, channel] floats"""
    with open(path, "rb") as f:
        data = f.read()
    i, fmt = 12, None
    while i + 8 <= len(data):
        kind, n = data[i:i + 4], struct.unpack_from("<I", data, i + 4)[0]
        if kind == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", data, i + 8)
        elif kind == b"data":
            n = n if n and i + 8 + n <= len(data) else len(data) - i - 8        # (a run that ends at once leaves the size open)
            n -= n % fmt[4]
            raw = data[i + 8:i + 8 + n]
            a = np.frombuffer(raw, "<i2").astype(np.float64) / 32768 if fmt[5] == 16 else np.frombuffer(raw, "<f4").astype(np.float64)
            return a.reshape(-1, fmt[1]), fmt[2]
        i += 8 + n + (n & 1)
    raise SystemExit(path + ": no samples")


def report(name, a, b):
    n = min(len(a), len(b))
    d = np.abs(a[:n] - b[:n])
    same = int(np.argmax(d.max(axis=1) > 0)) if d.any() else n
    noise, signal = float(np.sqrt((d ** 2).mean())), float(np.sqrt((a[:n] ** 2).mean()))
    print(f"{name}: {len(a)} / {len(b)} frames, equal up to frame {same} of {n}; loudness {signal:.5f}, difference {noise:.7f}, largest {d.max():.5f}")
    # A run waits whole seconds of game time more or less for its first files, and sounds start some milliseconds apart: each quarter of a
    # second of b is looked for within 4 s of the same place in a
    w, r = 12000, 192000
    ma, mb = a.mean(axis=1), b.mean(axis=1)
    best, level = [], []
    for i in range(r, n - w - r, w):
        y = mb[i:i + w]
        x = ma[i - r:i + w + r]
        if (y ** 2).mean() < 1e-7:
            continue
        size = 1 << 19
        c = np.fft.irfft(np.fft.rfft(x, size) * np.conj(np.fft.rfft(y, size)), size)[:2 * r + 1]
        e = np.cumsum(np.concatenate([[0], x ** 2]))
        power = np.maximum((e[w:] - e[:-w])[:2 * r + 1], 1e-9)
        q = c / np.sqrt(power * (y ** 2).sum())
        k = int(q.argmax())
        best.append(q[k])
        level.append(10 * np.log10((y ** 2).sum() / power[k]))
    best, level = np.array(best), np.abs(level)
    share = float((best > 0.99).mean()), float((best > 0.9).mean())
    print(f"    {len(best)} pieces with sound: {share[0]:.0%} found again exactly (correlation > 0.99), {share[1]:.0%} > 0.9, middle {np.median(best):.3f}; "
          f"loudness {np.median(level):.2f} dB apart in the middle, 9 of 10 within {np.percentile(level, 90):.1f} dB")
    return share


def main():
    scene = sys.argv[1] if len(sys.argv) > 1 else "race"
    base = os.path.join(compare.ROOT, "build", "port64", "sound", scene)
    exes = {"a": compare.newest32(), "a2": compare.newest32(), "b": os.path.join(compare.ROOT, "build", "port64", "deburn3_x64.exe")}
    with concurrent.futures.ThreadPoolExecutor(3) as ex:
        runs = {k: ex.submit(compare.play, scene, e, os.path.join(base, k), "60", 100, {"B3_AUDIO_WAV": os.path.join(base, k, "mix.wav")})
                for k, e in exes.items()}
        print(", ".join(f"{k} {r.result()['status']} in {r.result()['seconds']} s" for k, r in runs.items()))
    (a, rate), (a2, _), (b, _) = (wav(os.path.join(base, k, "mix.wav")) for k in exes)
    print(f"{a.shape[1]} channels, {rate} Hz, {len(a) / rate:.1f} s")
    same, other = report("32-bit twice ", a, a2), report("32 and 64 bit", a, b)
    ok = other[1] > same[1] - 0.05
    print("the 64-bit build's sound is as near to the 32-bit build's as that is to itself" if ok else "the 64-bit build's sound DIFFERS")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
