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
#include "HeadlessApiContext.h"

#include "PK-SampleLib/ApiContext/ApiContextFactory.h"
#include "PK-SampleLib/RenderIntegrationRHI/RendererCache.h"

#include <pk_rhi/include/AllInterfaces.h>

__PK_SAMPLE_API_BEGIN
//----------------------------------------------------------------------------

bool	SHeadlessApiContext::Create(RHI::EGraphicalApi api, bool debugLayer)
{
	PK_ASSERT(!Valid() && m_ApiManager == null);

	if (!CreateApiContext(api, true, m_WindowContext, m_ApiContext, m_ApiManager) ||
		m_ApiContext == null || m_ApiManager == null)
	{
		CLog::Log(PK_ERROR, "Headless rendering is not supported for graphics API %u", u32(api));
		Release();
		return false;
	}

	// fake swap-chain: keep it tiny as captures render into their own targets
	if (m_WindowContext == null ||
		!m_WindowContext->Init(api, "Headless", false, CUint2(8)) ||
		!m_ApiContext->InitRenderApiContext(debugLayer, m_WindowContext) ||
		!m_ApiManager->InitApi(m_ApiContext->GetRenderApiContext()))
	{
		CLog::Log(PK_ERROR, "Headless device creation failed (graphics API %u)", u32(api));
		Release();
		return false;
	}
	m_ApiInitialized = true;
	return true;
}

//----------------------------------------------------------------------------

void	SHeadlessApiContext::Release()
{
	if (m_ApiInitialized)
	{
		m_ApiContext->WaitAllRenderFinished();
		CRendererCacheInstance_UpdateThread::RenderThread_ClearAllGpuResources();
		SPassDescription::s_PassDescriptions.Clean();
		m_ApiManager->DestroyApi();
	}
	m_ApiInitialized = false;
	m_ApiContext = null;	// Before the API manager: Vulkan swap chain render targets release through it
	m_WindowContext = null;
	m_ApiManager = null;
}

//----------------------------------------------------------------------------

bool	SHeadlessApiContext::BeginFrame()
{
	if (!PK_VERIFY(Valid()))
		return false;
	const CGuid	swapChainImg = m_ApiContext->BeginFrame();
	if (!swapChainImg.Valid())
		return false;
	if (!m_ApiManager->UseSwapChain(0) ||
		!m_ApiManager->BeginFrame(swapChainImg))
		return false;
	CRendererCacheInstance_UpdateThread::RenderThread_FlushAllResources();
	return true;
}

//----------------------------------------------------------------------------

bool	SHeadlessApiContext::EndFrame()
{
	if (!PK_VERIFY(Valid()))
		return false;
	void	*renderFinished = m_ApiManager->EndFrame();
	return m_ApiContext->EndFrame(renderFinished);
}

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
