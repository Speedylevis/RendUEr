#pragma once

#include "CoreMinimal.h"
#include "SDFSceneTypes.ush"
#include <type_traits>

// Mirror of FSDFPrimitive in Shaders/Private/SDFPrimitives.ush
// Uploaded as StructuredBuffer<FSDFPrimitive>, so this byte layout is the GPU layout
struct FSDFPrimitive // stride lands on 64
{
	FVector3f Position;	// 0
	int32 Type;			// 12 SDF_TYPE_*
	FVector4f Rotation;	// 16
	FVector4f Params;	// 32 per type, see sdPrimitive()
	int32 Op;			// 48 SDF_OP_*
	float BlendRadius;	//52
	int32 Flags;		// 56 SDF_PRIM_FLAG_*
	int32 Pad;			// 60
};

static_assert(sizeof(FSDFPrimitive)						== 64,	"FSDFPrimitive stride must match the HLSL struct (64)");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Position)	== 0,	"FSDFPrimitive::Position offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Type)		== 12,	"FSDFPrimitive::Type offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Rotation)	== 16,	"FSDFPrimitive::Rotation offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Params)		== 32,	"FSDFPrimitive::Params offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Op)			== 48,	"FSDFPrimitive::Op offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, BlendRadius)	== 52,	"FSDFPrimitive::BlendRadius offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Flags)		== 56,	"FSDFPrimitive::Flags offset");
static_assert(STRUCT_OFFSET(FSDFPrimitive, Pad)			== 60,	"FSDFPrimitive::Pad offset");
static_assert(std::is_trivially_copyable_v<FSDFPrimitive>,		"FSDFPrimitive is uploaded with a memcpy");

// Shared constructors for every C++ scene source (authored, furnace, random)
// POD: every field is set explicitly (Pad included),
// so no uninitialized bytes reach the GPU or the bitwise compare
namespace SDFPrimUtil
{
	inline FVector4f QuatIdentity() { return FVector4f(0.0f, 0.0f, 0.0f, 1.0f); }
	
	inline FSDFPrimitive MakePrim(const FVector3f& Position, int32 Type, const FVector4f& Rotation,
		const FVector4f& Params, int32 Op, float BlendRadius, int32 Flags)
	{
		FSDFPrimitive P;
		P.Position = Position;
		P.Type = Type;
		P.Rotation = Rotation;
		P.Params = Params;
		P.Op = Op;
		P.BlendRadius = BlendRadius;
		P.Flags = Flags;
		P.Pad = 0;
		return P;
	}
}