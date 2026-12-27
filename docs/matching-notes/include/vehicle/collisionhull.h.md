# Matching notes: include/vehicle/collisionhull.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Clips a list of line segments (consecutive vertex pairs) against a plane, keeping the part with
dot(plane.xyz, p) <= plane.w. 0x0010C220: plane in ECX, vertex count in EDX, dst and src on the
stack (caller-pop). Returns the number of vertices written.
0x10C220: plane=ECX, count=EDX, dst/src on the stack (caller-pop). esc224: declared with the register
params after the stack ones; the caller ClipSegmentsToPlanes 0x10C0D0 113 -> 59 (orders with count or
plane after dst/src all 59; (plane, count, dst, src) and (count, plane, dst, src) 113). The callee
itself still takes plane=EAX/count=ECX (its n=0 result is not yet in EAX at entry): 160 either way.

0x0010AAD0: pair in EAX, body in ECX. Returns BuildContactManifold's hit flag (AL; 0x109EA0 stores it
at car +0x212, esc466).
