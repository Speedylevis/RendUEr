#include "SDFSceneBounds.h"

bool SDFSceneBounds::PrimLocalExtent(const FSDFPrimitive& Prim, FVector3f& OutExtent)
{
	const FVector4f& P = Prim.Params;
	switch (Prim.Type)
	{
	case SDF_TYPE_SPHERE: OutExtent = FVector3f(P.X); return true;
	case SDF_TYPE_BOX: OutExtent = FVector3f(P.X, P.Y, P.Z); return true; // rounding is inset, B is the outer extent
	case SDF_TYPE_CAPSULE: OutExtent = FVector3f(P.Y, P.X + P.Y, P.Y); return true; // X = half-height, Y = radius
	case SDF_TYPE_TORUS: OutExtent = FVector3f(P.X + P.Y, P.Y, P.X + P.Y); return true; // X = major, Y = minor
	default: return false; // planes, and any type added later without a bound
	}
}

FSDFSceneBounds SDFSceneBounds::Compute(TConstArrayView<FSDFPrimitive> Prims, float BlendScale)
{
	FSDFSceneBounds B;
	B.Min = FVector3f(TNumericLimits<float>::Max());
	B.Max = FVector3f(-TNumericLimits<float>::Max());
	
	for (const FSDFPrimitive& Prim : Prims)
	{
		// Same rule as SDFPrimActive: unbounded primitives are handled separately by every consumer
		if (Prim.Flags & SDF_PRIM_FLAG_UNBOUNDED) { continue; }
		
		// Fail safe: invalid bounds mean no culling, never wrong culling
		FVector3f Extent;
		if (!PrimLocalExtent(Prim, Extent)) { return FSDFSceneBounds(); }
		
		// Every op is included, not just unions
		// Cutters only remove material, but a cutter that reaches the ground carves it,
		// and the later ground shortcut must not skip that carving
		
		// |Extent| is a sphere around the local box: rotation-invariant, so no quaternion on the CPU
		// + K: every point a smooth union adds lies less than K from the primitive's surface
		// (and less than K/4 from what it blends into, so radius + K contains the whole fillet
		// PrimLocalExtent gives a sphere the extent (r,r,r), and Compute takes the vector's length,
		// so each sphere is bounded by sqrt(3r) instead of r and needs to be accounted for to get tighter bounds
		const float Core = (Prim.Type == SDF_TYPE_SPHERE) ? Prim.Params.X : Extent.Size();
		const float R = Core + Prim.BlendRadius * BlendScale;
		
		// Proving that DBG_BOUNDS can fail, will show magenta on the outer shapes, comment out when done testing
		//const float R = (Core + Prim.BlendRadius * BlendScale) * 0.5;
		
		B.Min = B.Min.ComponentMin(Prim.Position - FVector3f(R));
		B.Max = B.Max.ComponentMax(Prim.Position + FVector3f(R));
		B.bValid = true;
	}
	
	return B.bValid ? B : FSDFSceneBounds();
}