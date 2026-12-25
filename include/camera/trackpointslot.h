// The static result of GetTrackPoint 0x158790 (0x007547F0, guard 0x007547F8). (b4x) An inline function's static is one object for
// every file that expands it: the picker's 0xE0740 expands GetTrackPoint and writes the same point.
#ifndef CAMERA_TRACKPOINTSLOT_H
#define CAMERA_TRACKPOINTSLOT_H

#include "core/vec2.h"

__forceinline CVec2 &TrackPointSlot()
{
    static CVec2 s_point;               // 0x007547F0
    return s_point;
}

#endif
