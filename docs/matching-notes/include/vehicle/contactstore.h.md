# Matching notes: include/vehicle/contactstore.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The shared contact list every car's m_contacts (+0x200) starts with: the head and, behind it, the room for 64 triangles and their
surface ids. One object (q34x): its vectors' constructor puts it into LTCG's block of start-up objects at 0x5A3AA0; as three
objects the head and the two pools lay in the block of plain globals.
