"""A compiler-agnostic source permuter core (in the spirit of decomp-permuter).

  cparse  - C/C++ lexer, light statement tree, renderer, expression helpers
  mutate  - type guesses for temporaries and the weighted mutators (MUTATORS)
  source  - find a function body from an anchor, parse its signature
  search  - Adapter interface (build + score a variant) and the hill-climbing Search

Nothing here knows the project, the compiler or the score; tools/permuter.py is the Burnout 3 adapter.
"""
from .search import Adapter, BuildFailed, Options, Search  # noqa: F401
from .mutate import MUTATORS  # noqa: F401
