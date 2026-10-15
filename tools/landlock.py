"""One landing at a time across processes: landbatch.py takes this lock, so supervisor rounds, escalation landings
and a person's landbatch never commit at once. Two rounds committing together failed on git's index.lock
(sv14_01, sv23_01; 2026-10-15). A lock file older than `stale` seconds is from a dead process and is taken over.
build/supervisor/land.lock holds the owner's pid."""
import contextlib
import os
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PATH = os.path.join(ROOT, "build", "supervisor", "land.lock")


@contextlib.contextmanager
def land_lock(wait=1800, stale=1200):
    os.makedirs(os.path.dirname(PATH), exist_ok=True)
    end = time.time() + wait
    while True:
        try:
            fd = os.open(PATH, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.write(fd, str(os.getpid()).encode())
            os.close(fd)
            break
        except FileExistsError:
            try:
                if open(PATH).read().strip() == str(os.getppid()):
                    break   # the parent (an older supervisor that locks around landbatch) holds it for us
                if time.time() - os.path.getmtime(PATH) > stale:
                    os.remove(PATH)
                    continue
            except OSError:
                continue
            if time.time() > end:
                break   # go ahead anyway; callers retry on git's index.lock
            time.sleep(2)
    try:
        yield
    finally:
        try:
            if open(PATH).read().strip() == str(os.getpid()):
                os.remove(PATH)
        except OSError:
            pass
