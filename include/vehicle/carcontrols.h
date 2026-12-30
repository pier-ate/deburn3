// How a car is being steered (CCarControls) and the packed form kept in the recording of a race (CControlPacket).
#ifndef VEHICLE_CARCONTROLS_H
#define VEHICLE_CARCONTROLS_H

struct CSnapshotBuffer;
// Packed form: 3 bytes for the basic controls, 8 with the extra ones.
struct CControlPacket
{
    signed char   steer;                // [0] steer * 127
    unsigned char analog;               // [1] (brake * 7) << 5 | pedal * 31
    unsigned char buttons;              // [2] button bits (low 5) | extra << 5
    signed char   stickY;               // [3] stickY * 127 (8-byte form)
    int           packedCamera;         // [4] (8-byte form)

    void *Data() { return this; }       // the packet as raw stream bytes
};

// What a driver does with his car at one moment. The packed form rounds it. So that a replay runs exactly like the race, the
// race itself also uses the rounded values: Receive packs the controls into the recording and takes them out again.
struct CCarControls                     // 0x20 bytes
{
    unsigned char buttons;              // +0x00 low 5 bits
    char          pad01[7];
    float         brake;                // +0x08 the brake (CCarFields::m_brake), 0..1, 3 bits
    float         steer;                // +0x0C -1..1
    float         stickY;               // +0x10 the stick up and down (m_stickY), -1..1
    int           packedCamera;         // +0x14 the camera's rotation during a crash (m_packedCamera)
    float         pedal;                // +0x18 0..1, 5 bits
    int           pad1C;

    void Pack(CControlPacket *out, char extra);     // 0x0018FE20 (this=EDI, out=ESI, ret 4)
    void PackFull(CControlPacket *out, char extra); // 0x0018FE80 (this=EDI, out=ESI, ret 4)
    unsigned char Unpack(const CControlPacket *in);
    bool Receive(CSnapshotBuffer *snap, bool full); // 0x0018FFB0 (this=EAX, ret 8): record or replay one packet

    // Returns the top three bits of the buttons, which are 0 in every good packet.
    unsigned char UnpackBasic(const CControlPacket *in)
    {
        steer = in->steer * (1.0f / 127.0f);
        pedal = (in->analog & 0x1F) * (1.0f / 31.0f);
        brake = (in->analog >> 5) * (1.0f / 7.0f);
        buttons = in->buttons & 0x1F;
        return in->buttons >> 5;
    }
};

// 0x0018FEF0 (in=EAX, c=ECX). Must be a free function with the packet first.
unsigned char UnpackControls(const CControlPacket *in, CCarControls *c);
inline unsigned char CCarControls::Unpack(const CControlPacket *in) { return UnpackControls(in, this); }

#endif
