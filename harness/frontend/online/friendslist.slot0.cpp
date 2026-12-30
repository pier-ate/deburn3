// Stand-ins for CB3OnlineBuddiesMenuPage::Update (0x923F0, p496_fe): FriendsErrorTextId (0xFECE0, code=EAX,
// returns the text id in EAX and leaves ECX alone: a leaf with a table lookup).
int FriendsErrorTextId(int code)
{
    static volatile int s_lerrTable[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    return s_lerrTable[code & 7];
}
