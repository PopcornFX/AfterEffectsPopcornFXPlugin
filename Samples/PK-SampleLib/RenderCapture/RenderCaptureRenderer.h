#pragma once

//----------------------------------------------------------------------------
// This program is the property of Persistant Studios SARL.
//
// You may not redistribute it and/or modify it under any conditions
// without written permission from Persistant Studios SARL, unless
// otherwise stated in the latest Persistant Studios Code License.
//
// See the Persistant Studios Code License for further details.
//----------------------------------------------------------------------------

#include "PK-SampleLib/PKSample.h"
#include "PK-SampleLib/RHIRenderParticleSceneHelpers.h"

#include <pk_render_helpers/include/frame_collector/rh_frame_data.h>
#include <pk_imaging/include/im_image.h>

__PK_SAMPLE_API_BEGIN
//----------------------------------------------------------------------------

struct	SCamera;
class	CShaderLoader;

//----------------------------------------------------------------------------

namespace	RenderCapture
{
	struct	SFraming
	{
		CFloat3		m_LookAt = CFloat3(0.0f);
		float		m_Distance = 1.0f;
		float		m_ZNear = 1.0e-3f;
		float		m_ZFar = 1.0f;
	};

	SFraming	ComputeFraming(const CAABB &bounds, float fovDegrees, float distanceMultiplier);
	SSceneView	BuildSceneView(const SCamera &camera, ECoordinateFrame coordinateFrame);
}

//----------------------------------------------------------------------------

struct	SRenderCaptureDesc
{
	CUint2				m_TileSize = CUint2(256);
	CUint2				m_TileCount = CUint2(4);
	RHI::EPixelFormat	m_Format = RHI::FormatFloat16RGBA;	// Scene-linear, post-FX disabled

	CUint2		AtlasSize() const { return m_TileSize * m_TileCount; }
	u32			TileCapacity() const { return m_TileCount.x() * m_TileCount.y(); }
};

//----------------------------------------------------------------------------
// Renders particle frames into the tiles of a flipbook atlas

class	CRenderCaptureRenderer
{
public:
	bool					Init(	const RHI::PApiManager		&apiManager,
									CShaderLoader				*shaderLoader,
									CResourceManager			*resourceManager,
									const SRenderCaptureDesc	&desc);
	bool					Initialized() const { return m_ApiManager != null; }

	bool					SetScene(const SCamera &camera, const SBackdropsData &backdrops, ECoordinateFrame coordinateFrame);

	bool					RenderTile(u32 tileIndex, const SRHIDrawOutputs &drawOutputs);

	// atlas readable as soon as the frame is completed
	bool					RequestReadback();
	bool					ReadbackReady() const;
	PImage					ResolveReadback() const;

	CRHIParticleSceneRenderHelper	&RenderHelper() { return m_RenderHelper; }

private:
	RHI::PApiManager				m_ApiManager;
	SRenderCaptureDesc				m_Desc;
	CRHIParticleSceneRenderHelper	m_RenderHelper;
	RHI::PRenderTarget				m_TileRt;
	RHI::PRenderTarget				m_AtlasRt;
	RHI::PReadBackTexture			m_AtlasReadback;
	bool							m_ReadbackRequested = false;
};

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
