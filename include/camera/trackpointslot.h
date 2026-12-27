// The static result of GetTrackPoint 0x158790 (0x007547F0, guard 0x007547F8). It stands in an inline function so that 0xE0740,
// which expands GetTrackPoint, writes the same object.
#ifndef CAMERA_TRACKPOINTSLOT_H
#define CAMERA_TRACKPOINTSLOT_H

#include "core/vec2.h"

__forceinline CVec2 &TrackPointSlot()
{
    static CVec2 s_point;               // 0x007547F0
    return s_point;
}

#endif
