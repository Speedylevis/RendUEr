#include "SDFShaders.h"

IMPLEMENT_GLOBAL_SHADER(
	FSDFRaymarchPS,
	"/Plugin/SDFRenderer/Private/SDFRaymarch.usf",
	"MainPS",
	SF_Pixel);