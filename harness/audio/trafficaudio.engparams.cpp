// esc211: matched real bodies as callees of CVehicleSoundBank::Update 0x149730 / CVehicleSoundSlot::Update 0x14A0D0
// (R6h): CEngineVoice::Update3D 0x159330 (audio/enginevoicemove; the opaque stand-in put the voice in EDI, the game passes
// it in EBX: 0x149730 117 -> 84) and CEngineSoundEval::EvaluateCurves 0x158E30 (audio/enginecurves; neutral).
// GetEngineParamsOf 0x1594E0 / LimitParamChange 0x1595A0 stay stand-ins (their real bodies cost 0x14A0D0 7).
#include "../../src/audio/enginevoicemove.cpp"
#include "../../src/audio/enginecurves.cpp"
