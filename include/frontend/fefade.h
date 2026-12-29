// The front end's shared object g_frontEndShared (0x557880, 0x1A00 bytes): the menu colours, the 2D library's sprite pool, the widget list, the
// running screen with its fade, and the pool of the screens' texts, emptied when a screen closes.
#ifndef FRONTEND_FEFADE_H
#define FRONTEND_FEFADE_H

#include "core/vec4.h"
#include "cg1/unicode.h"                // UTF16

// The sprite pool: fixed-size blocks, one heap per layer. A block's header; the sprite follows it.
struct CFeBlock
{
    CFeBlock *next;
    CFeBlock *prev;
};

// Where the sprites' blocks come from; only its list of free ones is used here.
struct CFeHeap
{
    char      m_pad00[0x10];
    CFeBlock *freeList;                 // +0x10
};

// The blocks that one layer has taken from a heap.
struct CFeBlockList
{
    CFeHeap  *heap;                     // +0x00 owner of the free list
    CFeBlock *used;                     // +0x04 blocks in use
};

// One layer of the sprite pool: the sprites that are drawn together, with one blend mode and one clip rectangle.
struct CFeHeapLayer                     // 0x10 bytes
{
    int          mode;                  // +0x00 flags: 1 hidden, 2 added, 4 subtracted, 8 no filter, 0x10 textures repeat, 0x20 opaque
    CFeBlockList blocks;                // +0x04
    struct CGt2dFrame *m_clipNode;      // +0x0C the layer is drawn inside this node's rectangle; 0 = not clipped
};

// The 2D library's sprite-pool object at 0x557A20 (render2d/batch2d). Its +0x2C is the heap layer
// table. Free is 0x1C68C0 (mem=EAX, layer=ECX, this on the stack, ret 4).
struct CFeSpritePool
{
    // 0x1C6850: takes a free sprite node from a layer's heap and returns its payload (node+8);
    // `parent` (in practice m_rootNode) is stored at +0x38 of the node (this=ECX, layer=EAX,
    // parent on the stack, ret 4). The parameters must stay in this order, and it must be called directly, not
    // through a wrapper with another order.
    struct CFeSpriteDef *Alloc(int parent, int layer);
    void Free(int layer, void *mem);    // 0x1C68C0

    // The same function for the places where the game has it inlined (mostly loops, e.g. 0xD3860); elsewhere it calls
    // Free.
    __forceinline void FreeInline(void *mem, int layer)
    {
        CFeBlock *block = (CFeBlock *)mem - 1;
        CFeBlockList *list = &m_layers[layer].blocks;
        if (block->next)
            block->next->prev = block->prev;
        if (block->prev) {
            block->prev->next = block->next;
            block->prev = 0;
        } else {
            // The test looks pointless but must stay.
            list->used = block->next ? block->next : 0;
        }
        block->next = list->heap->freeList;
        if (block->next)
            block->next->prev = block;
        list->heap->freeList = block;
    }

    char          m_pad00[0x14];
    // +0x14 (0x557A34): the front end's root node, the `parent` every widget passes to Alloc. Must stay a
    // member, not a global of its own.
    int           m_rootNode;
    char          m_pad18[0x14];
    CFeHeapLayer *m_layers;             // +0x2C (0x557A4C)
};

// Transient strings handed to widgets; CFrontEndShared::Reset clears them. The methods are in frontend/flow/formattext.cpp (frontend/fetext.h).
class CFeStringPool
{
public:
    UTF16 *AddTime(float seconds);      // 0x64180 (this=EDI, seconds=XMM0)

    UTF16  m_buf[0xC00];
    UTF16 *m_next;                      // +0x1800 bump allocator for screen texts
};

class CFeWidget;

// The front end's shared state (see the top of the file).
struct CFrontEndShared
{
    enum { NUM_COLOURS = 26 };          // colour .. m_caption2

    // A screen ends by putting a number into m_result and starting a fade; the menu-flow state gets it as `b` of
    // STATEMSG_NOTIFY. What the numbers mean depends on the screen; most give 0 to 2 for "done" (1 is the usual one) and 3 for
    // "back". These mean the same wherever they are used; read what a screen does with 3 before you call it RESULT_BACK.
    enum EResult
    {
        RESULT_BACK           = 3,
        RESULT_OPEN_KEYBOARD  = 0x19,   // no code gives it; the lobbies open their chat keyboard, the others do nothing
        RESULT_KEYBOARD_LEFT  = 0x1A,   // the keyboard on the screen was left
        RESULT_KEYBOARD_DONE  = 0x1B,   // its text was accepted (sent while the screen stays open)
        // the online screens
        RESULT_GAME_LEFT      = 0x1D,
        RESULT_CHOOSE_CAR     = 0x1E,
        RESULT_FRIENDS_LOBBY  = 0x1F,   // to the lobby a friend is in
        RESULT_FRIENDS_GAME   = 0x20,   // to a friend's game
        RESULT_NAME_TAKEN     = 0x22,
        RESULT_GAME_OPTIONS   = 0x23,   // change the game's options
        RESULT_FRIENDS_LIST   = 0x24,
        RESULT_READ_MESSAGE   = 0x25,
        RESULT_REPORT_SENDER  = 0x26,   // of that message
        RESULT_GAME_GONE      = 0x28,
        RESULT_REPORT_PLAYER  = 0x2A,
        RESULT_PLAYER_STATS   = 0x2C,

        // The screen was left forwards. Which of the three it is depends only on the screen.
        RESULT_DONE_0         = 0,
        RESULT_DONE           = 1,      // the usual one
        RESULT_DONE_2         = 2,
        RESULT_PROFILE_READY  = 4,      // a profile was loaded or made: on to the main menu
        RESULT_IDLE           = 5,      // the title screen: 90 seconds without a button
        // the pause menu
        RESULT_RESUME         = 6,
        RESULT_RESTART        = 7,
        RESULT_RESTART_STAGE  = 8,      // only the present stage of the series
        RESULT_RETIRE         = 9,
        RESULT_QUIT_EVENT     = 0xB,
        RESULT_SOUND_OPTIONS  = 0x4C,
        RESULT_PAD_OPTIONS    = 0x4D,
        // signing in to the online service
        RESULT_SIGNED_IN      = 0x13,
        RESULT_LINK_FAILED    = 0x14,   // no Xbox Live link
        RESULT_CONNECT_FAILED = 0x15,   // the lobby server did not answer
        RESULT_SIGN_IN_FAILED = 0x16,   // no code gives it; the sign-in state answers it with the reason
        RESULT_NOT_SIGNED_IN  = 0x17,   // the terms were refused, or the sign-in failed with an error
        // the lists of online games
        RESULT_LEAVE_LIST     = 0x18,   // back to where the list was opened from
        RESULT_CREATE_GAME    = 0x2D,   // no game was found: make one
        // the results of an event. 0x47 is handled like RESULT_STAY; no code gives it
        RESULT_TALLY_DONE     = 0x40,   // of a crash event
        RESULT_TO_LOBBY       = 0x41,   // leave, back into the lobby of the online game
        RESULT_QUIT_GAME      = 0x42,   // leave the online game
        RESULT_ASK_LEAVE      = 0x43,   // not all have finished: ask
        RESULT_COUNTDOWN      = 0x44,   // yes: "leaving in .. seconds"
        RESULT_STAY           = 0x45,   // no, or the countdown was stopped
        RESULT_ASK_QUIT       = 0x46,
        // from single menus
        RESULT_EDIT_NAMES     = 0x3E,   // several players at this console: change the names of the players or teams
        RESULT_DRIVER_DETAILS = 0x49,   // from the map of the World Tour
        // from an option screen that stays open
        RESULT_OPTIONS_UNDONE  = 0x4A,  // back was pressed: the old options count again
        RESULT_OPTIONS_CHANGED = 0x4B   // an option has changed: let it be heard
    };

    // The values of m_phase.
    enum EPhase
    {
        // Each fade lasts 0.4 s.
        PHASE_START,                    // 0 the bars at the top and bottom slide in, before PHASE_FADE_IN
        PHASE_END,                      // 1 they slide out, after a forward or back fade with m_startFlag
        PHASE_FADE_IN,                  // 2
        PHASE_FORWARD,                  // 3 fades out, to the next screen
        PHASE_BACK,                     // 4 fades out, to the screen before
        PHASE_SHOWN,                    // 5 the screen is up and takes input
        PHASE_NONE                      // 6 no screen
    };

    CVec4 colour;                      // +0x000 the normal item colour
    CVec4 m_selected;                   // +0x010 the selected item
    CVec4 m_dimmed;                  // +0x020 the normal colour at an alpha of 0.4: a disabled item, an arrow at the end of a list
    CVec4 m_colour30;                   // +0x030 a darker blue: rows of the records list that are not selected, the help bar's box
    CVec4 m_text;                       // +0x040 titles and names, light blue ..
    CVec4 m_text2;                      // +0x050 .. and their outline or shadow, dark blue
    CVec4 m_colour60[6];                // +0x060 three pairs of a light and a dark colour; no reader known
    CVec4 m_boxColour;                      // +0x0C0 the inside of a box (render/boxsprite.cpp), nearly black
    CVec4 m_promptColour;                      // +0x0D0 the prompt bar's texts and the lit arrows of its direction pad
    CVec4 m_promptShade;                      // +0x0E0 the arrows that are not lit, half as bright
    CVec4 m_colourF0;                   // +0x0F0 the fine grid of the backgrounds, 0.2 opaque
    CVec4 m_black;                      // +0x100 lists
    CVec4 m_white;                      // +0x110
    CVec4 m_panelA;                     // +0x120
    CVec4 m_panelB;                     // +0x130
    CVec4 m_colour140;                  // +0x140 dark blue; no reader known
    CVec4 m_panelWide;                  // +0x150
    CVec4 m_colour160[2];               // +0x160 two shades of orange; no reader known
    CVec4 m_caption;                    // +0x180 yellow: numbers and captions
    CVec4 m_caption2;                   // +0x190 red
    CFeSpritePool     m_spritePool;           // +0x1A0 the sprite view
    int            m_numPools;          // +0x1D0 of the sprite view (CSpriteView::numPools)
    int            m_nextLayer;         // +0x1D4 next free layer number; each widget takes as many as it needs
    CFeWidget     *m_widgets;           // +0x1D8 list of registered widgets
    float          m_timer;             // +0x1DC of the running phase
    float          m_progress;          // +0x1E0 screen transition progress, 0..1
    int            m_phase;             // +0x1E4 EPhase
    int            m_result;            // +0x1E8 what the fade leads to (FeStartScreenForward / Back)
    int            m_pad;               // +0x1EC the pad that started it (g_game.input.acceptPad)
    void          *m_screen;            // +0x1F0 the current screen
    int            m_setupStage;        // +0x1F4 1, then 0x17 (as CGraphicsManager's); no reader found
    CFeStringPool  m_strings;           // +0x1F8
    bool           m_loadPictureWait;      // +0x19FC the loading screen is up but its picture is not read yet (screens/loadingscreen.cpp)
    bool           m_loading;           // +0x19FD something is being loaded: the next Update clears it, and opens the loading screen if no other screen is up
    bool           m_inGameMenu;        // +0x19FE a menu is open during a race
    bool           m_startFlag;         // +0x19FF the `flag` of FeStartScreenForward / Back

    void Reset();                       // 0x63670 (this=EAX)
    void Init();                  // 0x63050 (this=ESI): start-up
    void Update();                  // 0x636D0 (this=ESI; called by CB3Game::BeginTask): per-frame update
    bool Restart();                  // 0x63590 (this=ESI): resets the sprite view, HUD slot textures and the request block
    bool CloseScreen();                 // 0x27D20 (this=EAX): resets the front end if a screen is up
};
typedef char CFeFade_size_check[sizeof(CFrontEndShared) == 0x1A00 ? 1 : -1];

extern CFrontEndShared g_frontEndShared;                // 0x00557880

#endif
