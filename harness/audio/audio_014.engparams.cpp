// esc211: matched real bodies as callees of CVehicleSoundBank::Set 0x149730 / CVehicleSoundSlot::Set 0x14A0D0
// (R6h): CEngineVoice::Update3D 0x159330 (camera_009; the opaque stand-in put the voice in EDI, the game passes
// it in EBX: 0x149730 117 -> 84) and CEngineSoundEval::EvaluateCurves 0x158E30 (camera_006; neutral).
// GetEngineParamsOf 0x1594E0 / LimitParamChange 0x1595A0 stay stand-ins (their real bodies cost 0x14A0D0 7).
#include "../../src/camera/camera_009.cpp"
#include "../../src/camera/camera_006.cpp"
