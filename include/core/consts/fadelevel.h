// 0.35: also the source of core/consts/highlightfade.h.
#ifndef CORE_CONSTS_FADELEVEL_H
#define CORE_CONSTS_FADELEVEL_H

const float krFadeLevel = 0.35f;

inline bool AboveFadeLevel(float r) { return r > krFadeLevel; }

#endif
