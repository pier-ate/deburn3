# Host kernel pool leak (Windows dev machine, 2026-10-04)

**Symptom.** After about a day of permuter and harness runs, Windows reached critical memory and Claude Code's reaper
killed background jobs twice. User-mode processes accounted for only about 22 GB of the 47 GB committed.

**Measured** with `tools/pooltags.py` (NtQuerySystemInformation SystemPoolTagInformation, the data poolmon shows; no
admin needed) and a RAMMap snapshot:
- Paged pool was 8.6 GB and nonpaged pool 4.3 GB; both are normally under 1 GB.
- Leaked live objects:

  | Tag | Live objects | Memory |
  |---|---|---|
  | `Toke` (tokens) | 422,367 | 876 MB |
  | `File` | 3,291,128 | 1.26 GB |
  | `FMfn` (Filter Manager name cache) | 8.9 M | 3.7 GB |
  | `IoNm` | 3.26 M | 724 MB |
  | `Ntfc` | 3.23 M | 493 MB |
  | `IoFE` | 3.6 M | 249 MB |
  | `SQSF` (storqosflt.sys context, attached to each file object) | 3.25 M | 496 MB |

- Process and thread objects are freed normally: 440 live, matching the running processes.

**Controlled tests (20 launches each, tag diffs):**

| Launch | Leaks per launch |
|---|---|
| `cmd /c ver`, from Git Bash or from PowerShell | 1 token and about 2 file objects |
| `python -c pass` | 1 token |
| XDK `CL /?` | nothing measurable |
| a real CL compile | 1–2 tokens and about 1 job object |
| one harness build (`tryfn`) | about 29 file objects and 9 tokens |

So the leak is system-wide, not specific to the Bash tool's sandbox or the XDK compiler. Our process churn only
exposes it: the permuter starts compile and link processes several times a second, enough to leak gigabytes a day.

**Cause (not yet identified).** These are references to tokens and file objects that are taken and never released,
the signature of a kernel driver with process-create or file-open callbacks: a security, VPN, RGB/peripheral or
monitoring driver. Identifying it needs an elevated shell:
1. `fltmc filters`, to list the minifilters;
2. check driver tags with `findstr /m /l <tag> C:\Windows\System32\drivers\*.sys`, or `!poolfind` in a kernel
   debugger;
3. or eliminate suspects one at a time while running `python tools/pooltags.py --diff 60` during a harness loop.

Only a reboot frees the leaked pool.

**Mitigation in the pipeline:**
- run fewer permuter workers;
- watch the pool with `tools/pooltags.py` and pause the permuter when paged plus nonpaged pool grows past a threshold;
- reboot at a convenient point once pool use is high.
