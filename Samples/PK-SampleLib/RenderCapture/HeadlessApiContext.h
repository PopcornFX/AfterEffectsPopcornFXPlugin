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
#include "PK-SampleLib/ApiContext/IApiContext.h"
#include "PK-SampleLib/WindowContext/AWindowContext.h"

#include <pk_rhi/include/RHI.h>

__PK_SAMPLE_API_BEGIN
//----------------------------------------------------------------------------
// Windowless device used by asset generator that need it

struct	SHeadlessApiContext 
{
	PAbstractWindowContext	m_WindowContext;
	PApiContext				m_ApiContext;
	RHI::PApiManager		m_ApiManager;
	bool					m_ApiInitialized = false;

	bool	Valid() const { return m_ApiInitialized; }

	bool	Create(RHI::EGraphicalApi api, bool debugLayer);

	void	Release();

	bool	BeginFrame();
	bool	EndFrame();
};

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
