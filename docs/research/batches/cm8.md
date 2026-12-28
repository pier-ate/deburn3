# cm8: comments of RenderWare Audio

Comments only. Read whole: all files of `src/renderware/audio` (core, stream, convert, xbox) and `include/renderware/audio`. About 65 wrong or misleading comments corrected, about 45 explanations added. `commentcheck.py`: 0 files with other code, no address gone. Not reached: nothing.

## Wrong names (what the thing is)

1. Listener: `RwaListener.right`, `RwaSoundHeard.right` the side that is heard on the left (0x20B8F0: angle pi / 2 is the left speakers); `numSpeakers` of `_rwaPhysListenerHear` 0x1F7BC0 and `_rwaListenerFindNearest` 0x1F79B0 the device's rwaSPEAKERS*, not a number; `_rwaPhysListenerGetRolloffFactor`/`GetDopplerFactor` any word at 0x64/0x68, also used for a sound's wave and mix levels.
2. Voice and device: `RwaSoundList`, `_rwaSoundListSet`/`Get` 0x24D5E0/0x24D650, `rwaUUIDDeviceSetSoundList` and rwaeffectparam.c the list of the device's voices, the same as `RwaDeviceVoices`; `rwaVOICEUP`/`rwaVOICEAT`, `rwaUUIDVoiceSetUp`/`At`, `RwaSoundSource.up`/`at` position and velocity as the listener has them (0x1FC130, 0x20C670, 0x20C6D0); `rwaUUIDVoiceGetState` 0x20C970 plays without a position; `RwaMixDesc.hasSpeakers` outputs 1 to 4 only, not centre and subwoofer.
3. Stream: `RwaStreamSetVolume` 0x1F9460, `rwaSTREAMCOMMANDVOLUME`, `RwaStreamEngine.volume` a factor for the sample rate (0x200680); `minFree` the most buffers that may be in use when more are read (0x203610); `cuesLeft` buffers not yet given on; rwamixer.c, `rwaUUIDMixerClass` splits a buffer among the substreams.
4. File: `rwaFILEEVENTFINISHED` the file is open, `rwaFILEEVENT5` a read is done (both are the `rwaFILEPENDING*` that 0x1FCD40 passes on).
5. Others: `RwaWaveFormatIsSame` 0x1FA070 is in the range; rwanamed.c a list of types.

## Likely mistakes of the original (or our reading)

- Voice: 0x20B550 returns FALSE for every other object, which ends `RwaObjectForAll`, so only the first object can be the submix; 0x20B610 releases the buffer when SetMixBins fails, and 0x20D130 goes on with NULL.
- Device: 0x20A540 with the caller's own memory only sets a flag, the pointer is lost; it reads `encodedPan` and the effect routes, which the defaults 0x20A120 leave unset.
- Xbox waves and WMA: 0x20E170 copies `targetFormat.dataSize` bytes, whatever was asked for; 0x20E640 clears the rest of the wrong buffer at the end; 0x20E750 takes bytes for milliseconds; 0x20F030 uses the author's length for the description.
- Sounds: 0x1FC130 a sound without a position counts with full volume; 0x1FC3A0 gives the pan as -127..127 where -1..1 is wanted; 0x1FBE70 does not free the block when a voice's reference fails; 0x1FB680 always answers FALSE.
- Objects: 0x1F5C40, 0x1F5CB0 result unset if the first class has no function; 0x1F5D40 leaves a pin's last connection; 0x1FDA50 frees a type before taking it out of the list; 0x1F8B70, 0x1FD480 without tables do not store the numbers of slots; 0x1F5670 with an empty name runs backwards.
- Files: 0x1FD130 when the file cannot be opened only a message is made and the request waits for ever; 0x1FCA50 a read that failed is not noticed.
- Wave dictionaries: 0x1F6CA0 mode 1 reads every piece to the start of the block; 0x1F6EB0 a dictionary of the other byte order that is larger than a sector is not swapped; 0x1F6C40 clears the flags, so the memory is never freed; 0x1F6720 destroys the waves of the last dictionary twice.
- Stream file: 0x2024A0 frees `entries`, which lie inside the ring's memory; 0x203910 frees `memory2` with the wrong function, and after looking for a stream by name or UUID it goes back too little (probably this cannot work); 0x2043F0 sets the default malloc too late; 0x203610 a second seek to the same start leaves position 0; 0x202310 writes to address 0 when the ring is full.
- Stream engine: 0x200B00 the loop for the rate stops at once unless it is the highest; 0x200E90 links a chain of converters the wrong way round and can call itself for ever; 0x2011B0 takes the last class instead of the cheapest and leaks a list; 0x201500 notices different rates only when a later one is higher; converters call back without being counted in `pending`; 0x200BB0 is never called; 0x1F9170 the copy still points to the caller's name and UUID.
- Conversion: 0x2049D0 returns an unset size if there is no way; 0x2051F0 `&= ~(numChannels - 1)` is wrong for six channels; 0x205560 takes bytes from a number of samples; 0x207430 and 0x207A40 put the blocks in turns without `targetPosition`; 0x207A40 and 0x207430 decode all blocks although they begin at `position`; 0x207110 keeps its memory after a failure.

## Unclear

- `numInputs`/`numOutputs` of nodes; wave flags 0x20, 0x40, 0x80; `rwaWAVEFORMATFLAG4`; codec 0x36DC58; what `rwaSTREAMFILE3` was for; whether `RwaMixLevelsDestroy` 0x1F5A30 is meant to free the memory of the pointer it gets, too.
