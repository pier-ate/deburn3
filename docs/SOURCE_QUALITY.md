# Source quality

The [progress map](images/progress.svg) says whether the code is right. This map says how it reads: could somebody who knows C++, but not this game and not how it
was decompiled, open a file and follow what happens?

![Source quality: one square per source file](images/quality.svg)

## The colours

One square is one file or header under `src/` and `include/`.

| Colour | Meaning |
|---|---|
| Red, orange, yellow | the text checks find 50 lines or more, 10 to 49, 1 to 9 that a reader would stumble over, whether somebody has read the file or not |
| Blue | the checks find nothing. Nobody has said yet that the file reads well |
| **Green: reviewed** | somebody read the whole file, followed what it does and recorded it, the file is still the same, **and every check passes** |
| Grey | read once, but the file or what the checks find in it has changed since |

A search for text cannot see a wrong name, a comment that says something false, or a function that nobody can follow. That is what the reading is for. "Reviewed" means read
and passed: a file with one flagged line is not reviewed, whatever its record says about that line (the owner's rule, 2026-12-30; before that the record alone was counted).

The checks and what to do about each are in [CONTRIBUTING.md](CONTRIBUTING.md#before-you-commit); so are the style, the rules for names and comments, and what looks odd but must stay.

## What a review takes

1. **Read the whole file** and the headers that it owns, not only the flagged lines.
2. **Follow at least one behaviour from end to end**, through the callers and to whoever reads the result, for example from the button to the boost that is used up. Open those
   files. Do the names agree on both sides? Is one object described by two types?
3. **Compare claims with the code**: every name of a function, a member and a constant that matters in the file, and every comment that states a fact, a unit or a range.
4. **Could a newcomer follow it?** For each function: what it is for, what is surprising, what the numbers are. Say it in a comment where the code does not.
5. **Correct what you find**, and check that everything still matches ([before you commit](CONTRIBUTING.md#before-you-commit)).
6. **Record it only if nothing is left** that you would have to explain to the next reader. Open questions are allowed when the file itself says that they are open.
   A file that still has a flagged line can be recorded as read, but it keeps the colour of its findings until they are gone; write down what it needs.

7. **A second reader checks the review** against the code before it is recorded, and says so in the evidence. In the first round three of 18 checked reviews held a false statement, though
   the reviewers had followed real code. Their usual slips: they looked for a value's readers but not for everything that writes it; stopped one step early (the second index of a
   table); compared a header with the usual case only; and let a misleading file name pass.

Whoever wrote the file's names and comments should not be the one who reviews it, and the second reader is neither of them.

## Recording one

```sh
python tools/qualitymap.py --show src/hud/speedo.cpp      # the flagged lines, and at the end the file's fingerprint
python tools/qualitymap.py --record reviews.json          # adds them to docs/quality_reviews.json
git add src include && python tools/qualitymap.py         # draws the map and the README's table again
```

`reviews.json` holds, for each path, the fingerprint and the evidence:

```json
{"src/hud/speedo.cpp": {"sha256": "..", "evidence": "Followed the speed from CVehicle::m_speed to the needle's angle and the digits, with both callers in racehud.cpp. The two bare numbers are sprite rows, named in the comment above them."}}
```

The evidence says what was followed, where, and why remaining flags stay. "Looks good" is refused. So is a fingerprint that no longer fits the file.
The fingerprint covers the text and the flagged lines, so any edit, even of a comment, and any better check ends the review until somebody has looked again. When you rename a
file, take its old entry out. A change of a header can make a review of the files that use it doubtful without changing them: look at those yourself.
