"""winsdk.py picks the newest complete SDK: python tools/test_winsdk.py"""
import os
import tempfile

import winsdk


def make(kits, version, skip=""):
    for p in winsdk.NEEDED:
        path = os.path.join(kits, p.format(v=version))
        if skip and skip in path:
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "w").close()


with tempfile.TemporaryDirectory() as kits:
    make(kits, "10.0.9600.0")
    make(kits, "10.0.22621.0")                       # the answer: newer as a number than 9600, and complete
    make(kits, "10.0.26100.0", skip="ucrt")          # a part only
    make(kits, "10.0.28000.0", skip="mt.exe")
    os.makedirs(os.path.join(kits, "Include", "wdf"))
    assert winsdk.sdk_version(kits) == "10.0.22621.0", winsdk.sdk_version(kits)
with tempfile.TemporaryDirectory() as kits:
    make(kits, "10.0.26100.0", skip="ucrt")
    try:
        winsdk.sdk_version(kits)
    except SystemExit as e:
        assert "10.0.26100.0: no" in str(e)
    else:
        raise AssertionError("an incomplete SDK was accepted")
print("test_winsdk: ok")
