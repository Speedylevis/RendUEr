#include "SDFSceneBounds.h"
#include "SDFCvars.h"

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
		if (!PrimLocalExtent(Prim, Extent))
		{
			FSDFSceneBounds Unbounded;
			Unbounded.bCoversAll = false;
			return Unbounded;
		}
		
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

namespace SDFSceneBoundsImpl
{
	constexpr float SoftEps = 1e-4f; // SDF_SOFT_EPS in SDFOps.ush
	
	// Mirror of SDFEffectiveOp
	int32 EffectiveOp(const FSDFPrimitive& Prim, bool bCSG)
	{
		return (bCSG || Prim.Op == SDF_OP_NONE) ? Prim.Op : SDF_OP_UNION;
	}
	
	// Mirror of SDFQuatRotate, written out rather than FQuat4f so the convention can't differ
	FVector3f QuatRotate(const FVector4f& Q, const FVector3f& V)
	{
		const FVector3f U(Q.X, Q.Y, Q.Z);
		return V + 2.0f * FVector3f::CrossProduct(U, FVector3f::CrossProduct(U, V) + Q.W * V);
	}
}

FSDFAccelInfo SDFSceneBounds::ResolveAccel(TConstArrayView<FSDFPrimitive> Prims, const FSDFSceneBounds& Bounds, float BlendScale)
{
	using namespace SDFSceneBoundsImpl;
	
	const bool bGround = SDFCVars::Ground.GetValueOnAnyThread() != 0;
	const bool bCSG = SDFCVars::CSG.GetValueOnAnyThread() != 0;
	const bool bWantBox = SDFCVars::BoxInterval.GetValueOnAnyThread() != 0;
	const bool bWantGround = SDFCVars::AnalyticGround.GetValueOnAnyThread() != 0;
	
	FSDFAccelInfo Info;
	
	// Both shortcuts rest on one claim: outside the padded box,
	// every bounded primitive is farther than its own blend radius plus the pad
	if (!Bounds.bCoversAll)
	{
		Info.Reason = TEXT("bounds don't cover the scene (test sphere, or a primitive with no extent)");
		return Info;
	}
	
	// Same rule as SDFPrimActive: r.SDF.Ground 0 drops every unbounded primitive
	int32 NumUnbounded = 0;
	for (int32 i = 0; i < Prims.Num(); ++i)
	{
		if (bGround && (Prims[i].Flags & SDF_PRIM_FLAG_UNBOUNDED)) { ++NumUnbounded; Info.GroundIndex = i; }
	}
	
	// Box Interval: no unbounded primitive, nothing outside the padded box can pass the hit test
	if (NumUnbounded == 0)
	{
		Info.Mode = bWantBox ? SDF_ACCEL_BOX_INTERVAL : SDF_ACCEL_NONE;
		Info.Reason = bWantBox ? TEXT("no unbounded primitive active") : TEXT("r.SDF.BoxInterval 0");
		return Info;
	}
	
	// Analytical Ground
	if (!bWantGround) { Info.Reason = TEXT("r.SDF.AnalyticGround 0 (box interval can't act, ground is on)"); return Info; }
	if (NumUnbounded > 1) { Info.Reason = TEXT("more than one unbounded primitive"); return Info; }
	
	const FSDFPrimitive& G = Prims[Info.GroundIndex];
	if (G.Type != SDF_TYPE_PLANE) { Info.Reason = TEXT("unbounded primitive is not a plane"); return Info; }
	
	// A soft ground blends with whatever the fold holds when it arrives,
	// so outside the box the field would no longer be the plane alone
	if (EffectiveOp(G, bCSG) != SDF_OP_UNION || G.BlendRadius * BlendScale > SoftEps)
	{
		Info.Reason = TEXT("ground is not a hard union");
		return Info;
	}
	
	// An intersect folded after the ground clips the floor to the intersect's interior, which ends inside the box
	// Unions and subtracts after it are fine: outside the box they're more than K + Pad away
	for (int32 i = Info.GroundIndex + 1; i < Prims.Num(); ++i)
	{
		if (EffectiveOp(Prims[i], bCSG) == SDF_OP_INTERSECT)
		{
			Info.Reason = TEXT("an intersect is folded after the ground");
			return Info;
		}
	}
	
	const FVector3f LocalN(G.Params.X, G.Params.Y, G.Params.Z);
	if (LocalN.IsNearlyZero()) { Info.Reason = TEXT("degenerate plane normal"); return Info; }
	
	// sdPrimitive: dot(conj(q) * (P - Pos), N) == dot(P - Pos, q * N)
	// Not normalized: the solve must see the same G the march sees
	const FVector3f N = QuatRotate(G.Rotation, LocalN);
	Info.GroundPlane = FVector4f(N.X, N.Y, N.Z, -FVector3f::DotProduct(N, G.Position));
	Info.Mode = SDF_ACCEL_ANALYTICAL_GROUND;
	Info.Reason = TEXT("one hard ground plane");
	return Info;
}
