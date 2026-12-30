// PC port partial override of src/app/discerror.cpp (docs/research/pc-port.md "Port build"): nothing of the original is
// replaced; only its RwCameraShowRaster goes to PortShowRaster (port/rw/names.cpp), as in port/src/game/gameobj.cpp.
#define RwCameraShowRaster PortShowRaster
#include PORT_ORIGINAL_TU
