---
name: decomp-batch-pipeline
description: Run a matching-decompilation project as a pipeline of cheap model batches plus scripts. It covers queue → batch cutter → context pack → worker agent → integrate → permuter → escalation. Use it when setting up or scaling AI-assisted matching decompilation on any platform (N64/PS2/GC/Xbox/PC; IDO, GCC, MWCC or MSVC).
---

# Matching-decomp batch pipeline

The pipeline below was measured on an Xbox MSVC 7.1 `/GL`+`/LTCG` project: about 1,600 functions matched at about 76% of attempts. Each stage's job is to keep the expensive part, model context, small. The cost model is in the `subagent-cost-audit` skill.

## Stages

1. **Work queue (script).** List the unattempted functions with size, translation unit (TU) and name, sorted smallest first. Small functions match cheaply, and cost per match grows with size.
2. **Batch cutter (script).** Takes N≈10–15 functions from at most 2–3 TUs.
   - **Prefer TUs nobody has started.** Leftovers in started TUs are what earlier agents skipped as hard. Measured: 11/12 matched on fresh TUs vs 1/5 on leftovers. Send leftovers to the permuter or escalation instead.
   - **Skip suspect function starts** (see Guards).
3. **Context pack (script), one file per batch.** For each function it holds:
   - disassembly, the decompiler's pseudo-C, and the real extent;
   - callees with their observed calling convention, plus where each is declared or stubbed;
   - globals with known names and types;
   - struct offsets mapped to existing header fields;
   - the class declaration blocks involved;
   - a trimmed sibling source file and driver to copy the shape from.

   Put the rules sheet at the top and fit the whole pack to a token budget (about 1k tokens per function).
4. **Worker agent (cheap model, lean tool list).**
   - Task text: "read the pack in ONE Read call; 8 attempts per function, strictly; then mark NONMATCHING with notes; run the progress check only with a TU filter, in the foreground; write the report to `build/reports/<batch>.txt`; final message at most 5 lines".
   - Agents never run git and never open the disassembler GUI or project (it is single-process).
5. **Integrate (script).** Copy the report into the docs, merge the symbol rows, delete scratch variants, and re-run the progress check per TU. Re-check a lost match on its file alone before acting: a concurrent agent's edits cause false regressions. Then commit, staging files explicitly.
6. **Permuter (script, no inference).** Runs unattended on NONMATCHING functions.
   - **Type-aware mutations:** compile failures dropped from about 40% to about 0%.
   - **Process-based workers:** threads stall on the GIL.
   - **An auto-tidy pass** after a match reverts cosmetic changes.
   - **`--apply-matches`** applies matches with a regression check.
7. **Escalation (strong model, about 120 tool-call cap).** Only for a diff shared by many functions. Find the rule on one function, apply it to the rest, then write the rule as one line in the rules sheet so every later pack carries it.

## Guards that paid for themselves

- **False function starts:**
  - **What they are:** starts that are mid-instruction or inside the previous function, as computed by flow-following disassembly that tracks branches, jump tables and tail calls.
  - **Cost:** each one truncates the previous function in the harness, so it can never match.
  - **Fix:** detect them mechanically; remove only the unambiguous (mid-instruction) ones and review the rest.
- **Silent build failures.** If the harness exits with the same code for "a function differs" and "the build failed", a broken TU shows as 0/0 and nobody notices. Treat "annotations but no per-function results" as an ERROR, and print the compiler message.
- **Drift: annotations vs reality.**
  - **Check:** after every progress run, list functions annotated as matching whose harness result differs.
  - **Cause:** binary-search the commit history in a scratch git worktree, with untracked inputs linked in (directory junctions on Windows), to tell regressions from annotations that never held. Here all 43 drifted functions were the latter, written when the session limit cut agents off mid-task.
- **Shared-file blast radius.** Agents overwrite existing headers they think are new, and change signatures that stand-ins elsewhere define. When a batch deletes or changes lines in a header, or changes a source file that other harnesses compile in as a callee, re-run every TU that includes it.
- **Signatures drift between TUs.** A TU often carries its own prototype or stand-in for a callee that lives elsewhere. When an agent changes that function's return type in its home file, the other TU still declares the old one and stops linking, and no header change gives it away. After each batch, collect every function declared in the diff, compare return types across all declarations of each name in the tree, and re-check every TU that mentions a name that disagrees.
- **In-flight TU locks.** Two concurrent agents in one TU overwrite each other's work. A batch cutter should skip TUs held by recently cut batches that aren't integrated yet, plus any TUs an escalation has declared busy.
- **Keyword clusters overstate.** Grouping NONMATCHING notes by keyword is a good first pass, but triage before escalating: only 7 of 32 "XMM" notes were really about XMM numbering.
- **Cost controls that worked:**
  - a total tool-call cap per batch (about 70);
  - 6 functions per batch for mid-size code;
  - every variant counts toward the retry budget;
  - a one-function diff command (`tryfn`), so agents stop writing wrapper scripts.
- **The proof rule:** a per-function harness match is evidence only. Only the final full link reproducing the original checksum proves byte-identity, so report it that way.
- **Agent definitions load when the session starts.** Restart the session after editing the model or tools.
- **Tool names:** never give a tool script the name of a stdlib module (`queue.py`, `dis.py`).

## Platform-specific notes (MSVC /GL + /LTCG)

- A per-function harness must compile with `/GL` next to stand-in callers and callees, and link with `/LTCG`. Call sites change the callee's register convention and code.
- Rules found by escalation (one line each in the rules sheet):
  - **Stack-alignment mode:** propagates from `double`/8-byte-vector locals, including ones the optimiser deleted.
  - **XMM parameters:** float parameters follow the callee's own register allocation.
  - **Argument evaluation order:** right to left in declaration order, `this` last.
  - **Aggregate aliasing:** an array stored inside a larger global struct behaves differently from a standalone array.
