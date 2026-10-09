"""Tests for shell_guard.py. Run: python .claude/hooks/test_shell_guard.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(__file__))
from shell_guard import check  # noqa: E402

BLOCKED = [
    "cat > src/foo.cpp <<'EOF'\nint x;\nEOF",
    "cat <<EOF > build/x.py\nprint(1)\nEOF",
    "python - < build/x.py",
    "echo 'print(1)' | python",
    "sed -i 's/a/b/' src/world/environment.cpp",
    "sed -E -i.bak 's/a/b/' tools/x.py",
    "perl -pi -e 's/a/b/' include/x.h",
    "echo hi > docs/x.md",
    "echo hi >> PROGRESS.md",
    "python tools/x.py > tools/out.py",
    "git show HEAD:src/a.cpp | tee src/b.cpp",
    "python -c \"open('src/a.cpp','w').write('x')\"",
    "python -c \"from pathlib import Path; Path('x').write_text('y')\"",
    "Set-Content -Path src\\a.cpp -Value 'x'",
    "'x' | Out-File docs\\a.md",
    "Add-Content PROGRESS.md 'line'",
]

ALLOWED = [
    "python tools/progress.py > build/progress_full.log 2>&1",
    "python tools/harness.py a.cpp --show 2>/dev/null",
    "git commit -m \"a -> b: fix > compare\"",
    "grep -n \"=>\\|->\" src/a.cpp",
    "python -c \"import json; print(json.load(open('build/progress.json'))['matched'])\"",
    "ls -la > /tmp/listing.txt",
    "echo x > C:/Users/someone/AppData/Local/Temp/claude/scratch.txt",
    "python tools/xemurun.py --keys a >> build/xemu.log",
    "Get-Content PROGRESS.md -TotalCount 5",
    "cmd /c dir > $null",
    "Out-File -FilePath build\\log.txt",
    "python tools/x.py | Out-File -FilePath \"build\\log.txt\"",
    "grep -n \"Set-Content\" docs/RULES.md",
    "git log --format=%s -3",
    "python tools/progress.py aituning",
    "if [ $a -ge 3 ]; then echo ok; fi",
    "for i in $(seq 36); do grep -q X build/log && break; sleep 5; done",
]


class Guard(unittest.TestCase):
    def test_blocked(self):
        for c in BLOCKED:
            with self.subTest(c=c):
                self.assertIsNotNone(check(c), c)

    def test_allowed(self):
        for c in ALLOWED:
            with self.subTest(c=c):
                self.assertIsNone(check(c), c)


if __name__ == "__main__":
    unittest.main()
