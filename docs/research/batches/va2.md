# va2: names for the numbers in EA's online library

`src/eaonline` and `include/eaonline`, 21 files. `progress.py` on all of eaonline and on `friendslist`, `signin` and `buddydisplay`: 4254 of 4254, EA 433 of 433; `datacheck.py` has no row for eaonline. No full link. Evidence: `build/coord/second_va2.json`.

## Named

| Enum | Where | Proof |
|---|---|---|
| `BUDDYAPISTATE_`, `BUDDYMSG_NO_ERROR` | buddyapi.h | `BuddyApiConnectCb` makes them from the client's state and the answer to the login ('auth', 'user', 'netw'); same values as the game's `BUDDYCONN_` |
| `BUDDYCLIENTSTATE_` | buddyclient.h | the library's own texts, `g_apBuddyStateName`; 4 ("misc connection fail") is set by nothing |
| `BUDDYANSWER_` | buddyclient.h | the letters in `s_apAnswer` and `s_aReplyModes`, and which flags each case changes |
| `LOBBYSESSION_`, `LOBBYSTEP_` | lobbysession.h | the refusals 'tosa', 'shar', 'dupl' that lead to a state, and what `LobbySessionSend` does in it |
| `LOBBYEVENT_NO_ERROR` | lobbyapi.h | `LobbyApiEventT::iArg` of a good reply |
| `NETCONNSTEP_` | netconnxbox.cpp | the five cases of `NetConnIdleProcDirty` |
| `ARIESSTATE_` | protoaries.h | `ProtoAriesUpdate`; nothing sets `LISTENING` |
| `HTTPSTATE_`, `HTTPMODE_` | protohttp.h | `ProtoHttpUpdate`; mode 1 sends `HEAD`, 2 keeps the header, 4 throws away what does not fit |
| `PINGSTATE_`, `PINGTYPE_` | protoping.h | `ProtoPingStepUser` and `ProtoPingStepServer` |
| `SSLSTATE_` | protossl.h | the message each step of `SslUpdate` builds or reads, against the SSL 2 protocol |
| `SSLOID_` | protossl.h | the bytes in `g_aSslOid`, which are the standard identifiers |
| `RANKSTATE_`, `VIEWFIELD_` | rankquery.h, rankquery.cpp | the requests 'cate' and 'snap'; the member that each item of the list goes to |
| `XLUSERSTATE_`, `XLUSERSTATUS_`, `XLUSERWAIT_` | xluserxbox.h | `XlUserUpdate`; the states agree with the game's `XLUSER_` |

Also: the masks in `BuddyClientRespondBuddy` and `BuddyClientRespondGame` are written with the `BUDDY_` flags, and 'stat', 'list' and 'cate' as letters.

## Stays

- protoaries.cpp, the two flagged tests of `pKind`: it is a pointer.
- cryptmd5.cpp `a b c d X`: the names in RFC 1321.
- netconnxbox.cpp, the results of `XNetGetConnectStatus`, and protossl.cpp, the first byte of each SSL message: a comment beside them says what they are.
- xluserxbox.cpp, `iMessage` (an index into the caller's table) and `launch.uCode` 6, 7, 8.

## For the rename at the end

Bare numbers in files of other areas that these enums name:

| Where | Old | New |
|---|---|---|
| accountdetails.cpp:733, newsandterms.cpp:314, terms.cpp:214 `ProtoHttpRequest` | 3 | `HTTPMODE_BODY` |
| src/cg1/online/buddyclient.cpp:294, 303, 311 `BuddyApiRespond` | 0, 1, 2 | `BUDDYANSWER_ACCEPT`, `_REJECT`, `_TAKE_BACK` |
| src/cg1/online/lobbyclient.cpp:988, 1031 `LobbySessionTransition` | 2, 1 | `LOBBYSESSION_SIGN_IN`, `LOBBYSESSION_CONNECT` |

Three sets of values now have a name in the library and another in the game: `BUDDYAPISTATE_` / `BUDDYCONN_`, `XLUSERSTATE_` / `XLUSER_`, `XLUSERSTATUS_FAILED` / `XLUSERERROR_FAILED`. One set for both would do.

## Possible mistakes of the original

None new.
