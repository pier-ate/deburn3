// The ids of the sounds that the code asks for by number: g_sfx.Play and SfxPlayInline (audio/sfxplayer.h, which includes this file), the
// looped sounds of the track and the sounds of a surface.
//
// An id is not a hash but the sound's name as the game's own sound banks have it: a CgsID, up to 12 characters in base 40
// (cg1/cgsid.h). The names here are those names, without the _ at the end that some are filled up with. To read or make one:
//   python tools/numbernames.py --id 0xB701A7E2A9E00000
//   python tools/numbernames.py --id KBMOVE
// They are macros because an enumerator of this compiler has only 32 bits.
//
// A sound that stands in the game's data as a constant of its own, `const CgsID kShuntSound = ..;  // 0x0039C358`, keeps that constant.
// Where the menus play BACK, SELECT, KBMOVE or VERTICAL, look first whether one of CSfxPlayer's functions (PlayBack, PlaySelect, ..) or
// PlayFeStartSound / PlayFeBackSound (frontend/fescreen.h) is the same code.
#ifndef AUDIO_SOUNDIDS_H
#define AUDIO_SOUNDIDS_H

// The menus.
#define SOUND_SELECT        0xB701A7E2A9E00000ui64
#define SOUND_BACK          0x53706B33CF000000ui64
#define SOUND_VERTICAL      0xC87DF1D0C73E0000ui64      // up or down in a list
#define SOUND_KBMOVE        0x880224A458A40000ui64      // the keyboard on the screen: another key, also left and right in a row
#define SOUND_KBSELECT      0x88077E0F66D38000ui64
#define SOUND_KBDEL         0x87F985B778000000ui64
#define SOUND_GTURN         0x735FBF1658400000ui64      // the globe of the world map turns
#define SOUND_GSWEEP        0x733C0C755C900000ui64
#define SOUND_GLOBEHIGH     0x722FC1FF9B963800ui64
#define SOUND_ROADSHOW      0xB299CF5E2352B000ui64
#define SOUND_RESOLVE       0xB1364C0B2E8A8000ui64
#define SOUND_ICONHILITE    0x7C84FEBD5F43FA40ui64
#define SOUND_ICONPULSE     0x7C84FFF9FF6B8A00ui64
#define SOUND_TEXTMED       0xBCDF4D7A44AC0000ui64
#define SOUND_LINES         0x8ED9B9DFCF600000ui64
#define SOUND_ZOOM          0xE137F7FCF1000000ui64
#define SOUND_ZOOMOUT       0xE137FC2324D40000ui64
#define SOUND_TICK_BOX      0xBD608E178EA1C000ui64
#define SOUND_PAINT1        0xA4F3B88CE6900000ui64
#define SOUND_PAINT2        0xA4F3B88DDAB40000ui64

// Online.
#define SOUND_GAMEMADE      0x709430088FB41000ui64
#define SOUND_GAMESHUT      0x709430F4887C8000ui64
#define SOUND_GAMESTART     0x709430FF7FEBA000ui64
#define SOUND_JOINEDGAME    0x84108E6819EC2440ui64
#define SOUND_PLAYERJOIN    0xA6864CCE3352D480ui64
#define SOUND_PLAYERLEFT    0xA6864CCE3DFE6C00ui64
#define SOUND_MAILGOT       0x937D5199EDFC0000ui64
#define SOUND_BUDDY_NEG     0x565A446C12F79E00ui64
#define SOUND_BUDDY_POS     0x565A446C20BEF600ui64

// The display in a race and the count of a result.
#define SOUND_HUD_POPUP     0x79477E7C94566800ui64
#define SOUND_TDOWN         0xBCB1BCEECD400000ui64      // a takedown
#define SOUND_TDOWNSP       0xBCB1BD0D08820000ui64
#define SOUND_STEAL         0xB929D77B9C000000ui64
#define SOUND_SPEEDUP       0xB894EB49168A0000ui64
#define SOUND_CHECK         0x5A48FEB638600000ui64
#define SOUND_TIMER         0xBD69B91E81C00000ui64
#define SOUND_BAD           0x5370D087C0000000ui64
#define SOUND_FLASH         0x6C51001C37800000ui64
#define SOUND_MEDAL1        0x940D6B9284900000ui64
#define SOUND_MEDAL2        0x940D6B9378B40000ui64
#define SOUND_TROPHY        0xBEBB1CDB8DB40000ui64
#define SOUND_DING          0x6048D35D03000000ui64
#define SOUND_STAR          0xB9267F8F66000000ui64
#define SOUND_SWOOSH        0xB9A33E7654300000ui64
#define SOUND_COUNT         0x5B5CED8476000000ui64
#define SOUND_MULTI         0x96695B9936200000ui64
#define SOUND_NMULTI        0x9B19A72E3AF40000ui64
#define SOUND_NEW_CAR       0x99F1D4EB504F0000ui64
#define SOUND_CASH          0x59515DBEAC000000ui64
#define SOUND_CASH2         0x59515E7D68200000ui64
#define SOUND_HBREAK        0x769034D7F95C0000ui64      // heartbreaker
#define SOUND_CBREAK        0x5975A035F95C0000ui64      // crashbreaker
#define SOUND_P_CASH        0xA8B667C926300000ui64      // the points after an event
#define SOUND_P_MULTI       0xA8C02E2F34AC8000ui64
#define SOUND_P_SWSH1       0xA8C5D19D149A0000ui64
#define SOUND_P_SWSH2       0xA8C5D19D1AB48000ui64
#define SOUND_P_TOTAL       0xA8C6907927500000ui64
#define SOUND_TAKE          0xBC3DD1DDC9000000ui64
#define SOUND_TAKE1         0xBC3DD2765F800000ui64
#define SOUND_TAKE2         0xBC3DD29C85200000ui64
#define SOUND_TAKE3         0xBC3DD2C2AAC00000ui64
#define SOUND_TAKE4         0xBC3DD2E8D0600000ui64

// What the tyres roll on.
#define SOUND_TAR           0xBC43F177F0000000ui64
#define SOUND_GVL           0x73A1281E40000000ui64      // gravel
#define SOUND_WOOD          0xCFC1692A08000000ui64
#define SOUND_METAL         0x941C524134000000ui64
#define SOUND_SNOW          0xB85422C37B000000ui64

// What a car hits: the props of the tracks and the loads of the trucks.
#define SOUND_BARREL        0x537E8FD3B1000000ui64
#define SOUND_BARRIERHIT13  0x537E906654C18AA6ui64
#define SOUND_BOAT          0x55784E69E8000000ui64
#define SOUND_BOATPAYHIT    0x557852A3504B0A00ui64
#define SOUND_CABLEDRUMH    0x5941A311061CF700ui64
#define SOUND_CBLDRUM       0x5970064FC9FA8000ui64
#define SOUND_CONTAINER     0x5B568999817A5C00ui64
#define SOUND_CONTAINERH    0x5B568999817AD900ui64
#define SOUND_CRATE1M       0x5BBA30EB90C68000ui64
#define SOUND_HAYBAIL1      0x76716724D92C4000ui64
#define SOUND_HAYBAIL2      0x76716724D9535000ui64
#define SOUND_HAYBALEHIT    0x767167278D650A00ui64
#define SOUND_LOG           0x8FB24F74B8000000ui64
#define SOUND_METALBOXHT13  0x941C524F385610A6ui64
#define SOUND_MTLBARRIER13  0x9643AE7D4DB8A626ui64
#define SOUND_OILDRUMHIT    0xA04E303B8D1D0A00ui64
#define SOUND_WOODENBOXH13  0xCFC16BCBACFD55A6ui64
#define SOUND_WOODLOGHIT    0xCFC16CD7C5E60A00ui64

#endif
