// Optional Premiere capabilities: a missing suite leaves the native controls and pass-through available.
#pragma once
#include "GlassPremiere.h"

inline bool StudioHasSuite(PF_InData* in, const char* name, int version)
{
	return bool(GlassSuite<void>(in, name, version));
}

inline bool StudioAvailable(PF_InData* in)
{
	return StudioHasSuite(in, kPFEffectCustomUISuite, kPFEffectCustomUISuiteVersion1) &&
		StudioHasSuite(in, kDRAWBOT_DrawSuite, kDRAWBOT_DrawSuite_Version1) &&
		StudioHasSuite(in, kDRAWBOT_SupplierSuite, kDRAWBOT_SupplierSuite_Version1) &&
		StudioHasSuite(in, kDRAWBOT_SurfaceSuite, kDRAWBOT_SurfaceSuite_Version1) &&
		StudioHasSuite(in, kDRAWBOT_PathSuite, kDRAWBOT_PathSuite_Version1);
}

inline void PremiereSetup(PF_InData* in)
{
	GlassSuite<PF_UtilitySuite4> util(in, kPFUtilitySuite, kPFUtilitySuiteVersion4);
	if (util) util->EffectWantsCheckedOutFramesToMatchRenderPixelFormat(in->effect_ref);
	GlassSuite<PF_BackgroundFrameSuite1> bg(in, kPFBackgroundFrameSuite, kPFBackgroundFrameSuiteVersion1);
	if (bg) {
		bg->AddSupportedBackgroundTransferMode(in->effect_ref, PF_Xfer_IN_FRONT, PrPixelFormat_BGRA_4444_8u);
		bg->AddSupportedBackgroundTransferMode(in->effect_ref, PF_Xfer_IN_FRONT, PrPixelFormat_BGRA_4444_32f);
	}
}

struct PremiereBackground {
	GlassSuite<PF_BackgroundFrameSuite1> suite;
	PF_EffectWorld* frame = nullptr;
	explicit PremiereBackground(PF_InData* in) : suite(in, kPFBackgroundFrameSuite, kPFBackgroundFrameSuiteVersion1)
	{
		PF_TransferMode mode = PF_Xfer_IN_FRONT;
		// shortcut: background delivery depends on Premiere's render pipeline; verify_pr.ps1 gates the direct-clip workflow.
		if (!suite || suite->GetBackgroundFrame(in->effect_ref, &frame, &mode) || mode != PF_Xfer_IN_FRONT) frame = nullptr;
	}
};
