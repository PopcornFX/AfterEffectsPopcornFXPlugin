//----------------------------------------------------------------------------
// This program is the property of Persistant Studios SARL.
//
// You may not redistribute it and/or modify it under any conditions
// without written permission from Persistant Studios SARL, unless
// otherwise stated in the latest Persistant Studios Code License.
//
// See the Persistant Studios Code License for further details.
//----------------------------------------------------------------------------

#include "precompiled.h"
#include "RenderCaptureRenderer.h"

#include "PK-SampleLib/Camera.h"
#include "PK-SampleLib/SampleUtils.h"
#include "PK-SampleLib/ShaderLoader.h"

#include <pk_rhi/include/AllInterfaces.h>
#include <pk_geometrics/include/ge_coordinate_frame.h>

__PK_SAMPLE_API_BEGIN
//----------------------------------------------------------------------------

namespace	RenderCapture
{
	SFraming	ComputeFraming(const CAABB &bounds, float fovDegrees, float distanceMultiplier)
	{
		SFraming		framing;
		const float		halfAngle = Units::DegreesToRadians(fovDegrees) * 0.5f;
		const float		phi = TNumericConstants<float>::PiHalf() - halfAngle;

		const float		radius = PKMax(bounds.Extent().Length() * 0.5f, 1.0e-3f);
		framing.m_LookAt = bounds.Center();
		framing.m_Distance = (cosf(phi) + sinf(phi) * tanf(phi)) * radius * distanceMultiplier;
		framing.m_ZNear = PKMax(1.0e-3f, framing.m_Distance - radius * 2.0f);
		framing.m_ZFar = PKMin(1.0e+7f, framing.m_Distance + radius * 2.0f);
		return framing;
	}

	//----------------------------------------------------------------------------

	SSceneView	BuildSceneView(const SCamera &camera, ECoordinateFrame coordinateFrame)
	{
		CFloat4x4	userToInternal = CFloat4x4::IDENTITY;
		CCoordinateFrame::BuildTransitionFrame(coordinateFrame, Frame_RightHand_Y_Up, userToInternal);

		SSceneView	view;
		view.m_InvViewMatrix = (camera.View() * userToInternal).Inverse();
		view.m_NeedsSortedIndices = true;
		return view;
	}
}

//----------------------------------------------------------------------------

bool	CRenderCaptureRenderer::Init(	const RHI::PApiManager		&apiManager,
										CShaderLoader				*shaderLoader,
										CResourceManager			*resourceManager,
										const SRenderCaptureDesc	&desc)
{
	PK_ASSERT(!Initialized());
	if (!PK_VERIFY(apiManager != null) ||
		!PK_VERIFY(All(desc.m_TileSize > 0U) && All(desc.m_TileCount > 0U)))
		return false;

	m_Desc = desc;
	m_TileRt = apiManager->CreateRenderTarget(RHI::SRHIResourceInfos("Render Capture Tile"), desc.m_Format, desc.m_TileSize, true);
	m_AtlasRt = apiManager->CreateRenderTarget(RHI::SRHIResourceInfos("Render Capture Atlas"), desc.m_Format, desc.AtlasSize(), true);
	if (m_TileRt == null || m_AtlasRt == null)
	{
		CLog::Log(PK_ERROR, "Render capture: could not create the render targets (tile %ux%u, atlas %ux%u)", desc.m_TileSize.x(), desc.m_TileSize.y(), desc.AtlasSize().x(), desc.AtlasSize().y());
		return false;
	}
	m_AtlasReadback = apiManager->CreateReadBackTexture(RHI::SRHIResourceInfos("Render Capture Atlas Readback"), m_AtlasRt);
	if (m_AtlasReadback == null)
	{
		CLog::Log(PK_ERROR, "Render capture: could not create the readback texture");
		return false;
	}

	// Same render passes as the editor flipbook renderer with disabled Post-FXs
	const SParticleSceneOptions	sceneOptions;
	if (!m_RenderHelper.Init(apiManager, shaderLoader, resourceManager, CRHIParticleSceneRenderHelper::InitRP_AllExceptBloom))
	{
		CLog::Log(PK_ERROR, "Render capture: could not initialize the render helper");
		return false;
	}
	if (!m_RenderHelper.Resize(TMemoryView<const RHI::PRenderTarget>(m_TileRt)))
	{
		CLog::Log(PK_ERROR, "Render capture: could not resize the render helper to %ux%u", desc.m_TileSize.x(), desc.m_TileSize.y());
		return false;
	}
	if (!m_RenderHelper.SetupPostFX_Distortion(sceneOptions.m_Distortion, true) ||
		!m_RenderHelper.SetupPostFX_ToneMapping(sceneOptions.m_ToneMapping, sceneOptions.m_Vignetting, false, true, false) ||
		!m_RenderHelper.SetupPostFX_ColorRemap(sceneOptions.m_ColorRemap, true) ||
		!m_RenderHelper.SetupPostFX_FXAA(sceneOptions.m_FXAA, true, false) ||
		!m_RenderHelper.SetupPostFX_Overdraw(sceneOptions.m_Overdraw, true))
	{
		CLog::Log(PK_ERROR, "Render capture: could not set up the post-FX passes");
		return false;
	}
	if (!m_RenderHelper.SetupShadows())
	{
		CLog::Log(PK_ERROR, "Render capture: could not set up the shadows");
		return false;
	}
	m_RenderHelper.EnablePostFX(false);
	m_RenderHelper.EnableBrushBackground(false);
	m_RenderHelper.SetDeferredMergingMinAlpha(0.0f);

	m_ApiManager = apiManager;
	return true;
}

//----------------------------------------------------------------------------

bool	CRenderCaptureRenderer::SetScene(const SCamera &camera, const SBackdropsData &backdrops, ECoordinateFrame coordinateFrame)
{
	if (!PK_VERIFY(Initialized()))
		return false;
	SSceneInfoData	sceneInfo;
	Utils::SetupSceneInfoData(sceneInfo, camera, coordinateFrame);
	return	m_RenderHelper.SetSceneInfo(sceneInfo, coordinateFrame) &&
			m_RenderHelper.SetBackdropInfo(backdrops, coordinateFrame);
}

//----------------------------------------------------------------------------

bool	CRenderCaptureRenderer::RenderTile(u32 tileIndex, const SRHIDrawOutputs &drawOutputs)
{
	if (!PK_VERIFY(Initialized()) ||
		!PK_VERIFY(tileIndex < m_Desc.TileCapacity()))
		return false;

	if (!m_RenderHelper.RenderScene(CRHIParticleSceneRenderHelper::RenderTargetDebug_NoDebug, drawOutputs, 0))
		return false;

	RHI::PCommandBuffer	postRenderCmdBuff = m_ApiManager->CreateCommandBuffer(RHI::SRHIResourceInfos("Render Capture Post Render"));
	if (postRenderCmdBuff == null)
		return false;
	const u32		row = tileIndex / m_Desc.m_TileCount.x();
	const u32		atlasRow = m_ApiManager->ApiName() == RHI::GApi_Metal ? m_Desc.m_TileCount.y() - 1 - row : row;	// Metal stores render targets bottom-up and its readback flips the whole atlas
	const CUint2	dst = CUint2(tileIndex % m_Desc.m_TileCount.x(), atlasRow) * m_Desc.m_TileSize;
	postRenderCmdBuff->Start();
	postRenderCmdBuff->CopyTexture(	m_TileRt->GetTexture(), m_AtlasRt->GetTexture(),
									0, 0, 0, 0,
									CUint3(0), CUint3(dst, 0), CUint3(m_Desc.m_TileSize, 1));
	postRenderCmdBuff->Stop();
	return m_ApiManager->SubmitCommandBufferDirect(postRenderCmdBuff);
}

//----------------------------------------------------------------------------

bool	CRenderCaptureRenderer::RequestReadback()
{
	if (!PK_VERIFY(Initialized()))
		return false;
	RHI::PCommandBuffer	cmdBuff = m_ApiManager->CreateCommandBuffer(RHI::SRHIResourceInfos("Render Capture Readback"));
	if (cmdBuff == null)
		return false;
	cmdBuff->Start();
	const bool	recorded = cmdBuff->ReadBackRenderTarget(m_AtlasRt, m_AtlasReadback);
	cmdBuff->Stop();
	m_ReadbackRequested = recorded && m_ApiManager->SubmitCommandBufferDirect(cmdBuff);
	return m_ReadbackRequested;
}

//----------------------------------------------------------------------------

bool	CRenderCaptureRenderer::ReadbackReady() const
{
	return m_ReadbackRequested && m_AtlasReadback->IsReadable();
}

//----------------------------------------------------------------------------

PImage	CRenderCaptureRenderer::ResolveReadback() const
{
	if (!PK_VERIFY(ReadbackReady()))
		return null;
	return m_ApiManager->CreateImageFromReadBackTexture(m_AtlasReadback);
}

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
