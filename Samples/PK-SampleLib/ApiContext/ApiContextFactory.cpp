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

#include <ApiContextConfig.h>

#include "ApiContextFactory.h"
#include "WindowContext/SdlContext/SdlContext.h"
#include "WindowContext/OffscreenContext/OffscreenContext.h"
#include "ApiContext/Metal/MetalContextFactory.h"
#include <pk_rhi/include/AllInterfaces.h>
#include <pk_rhi/include/null/NullApiManager.h>

#if	(PK_BUILD_WITH_OGL_SUPPORT != 0)
#include "ApiContext/OpenGL/GLContext.h"
#include <pk_rhi/include/opengl/OpenGLApiManager.h>
#endif

#if (PK_BUILD_WITH_VULKAN_SUPPORT != 0)
#	include "ApiContext/Vulkan/VulkanContext.h"
#	include <pk_rhi/include/vulkan/VulkanApiManager.h>
#endif

#if (PK_BUILD_WITH_D3D12_SUPPORT != 0)
#	include "ApiContext/D3D/D3D12Context.h"
#	include <pk_rhi/include/D3D12/D3D12ApiManager.h>
#endif

#if (PK_BUILD_WITH_D3D11_SUPPORT != 0)
#	include "ApiContext/D3D/D3D11Context.h"
#	include <pk_rhi/include/D3D11/D3D11ApiManager.h>
#endif

#if (PK_BUILD_WITH_ORBIS_SUPPORT != 0)
#	include "WindowContext/OrbisContext/OrbisApplicationContext.h"
#	include "ApiContext/Orbis/OrbisGraphicContext.h"
#	include <pk_rhi/include/orbis/OrbisApiManager.h>
#endif

#if (PK_BUILD_WITH_UNKNOWN2_SUPPORT != 0)
#	include "WindowContext/UNKNOWN2Context/UNKNOWN2ApplicationContext.h"
#	include "ApiContext/UNKNOWN2/UNKNOWN2GraphicContext.h"
#	include <pk_rhi/include/UNKNOWN2/UNKNOWN2ApiManager.h>
#endif

#if defined(PK_DURANGO)
#	include "WindowContext/DurangoContext/DurangoApplicationContext.h"
#	include "ApiContext/Durango/D3D11DurangoGraphicContext.h"
#	include "ApiContext/Durango/D3D12DurangoGraphicContext.h"
#endif

#if defined(PK_SCARLETT)
	// TODO: Change this, Scarlett should NOT include Durango files.
	// Prevents clean SDK separation when packaging SDKs and excluding platform files
	// that are not validated by the vendor for the current licensee
#	include "ApiContext/Durango/D3D12DurangoGraphicContext.h"
#endif

#if defined(PK_GDK)
#	include "WindowContext/GdkContext/GdkContext.h"
#endif

#if defined(PK_NX)
#	include "WindowContext/NXContext/NXApplicationContext.h"
#endif

__PK_SAMPLE_API_BEGIN
//----------------------------------------------------------------------------

bool	CreateApiContext(RHI::EGraphicalApi api, bool offscreen, PAbstractWindowContext &outWindowContext, PApiContext &outApiContext, RHI::PApiManager &outApiManager)
{
	outWindowContext = null;
	outApiContext = null;
	outApiManager = null;

#if	(PK_BUILD_WITH_SDL != 0)
	if (offscreen)
		outWindowContext = PK_NEW(COffscreenContext);
	else
		outWindowContext = PK_NEW(CSdlContext);
#elif defined(PK_DURANGO) && !defined(PK_GDK)
	outWindowContext = PK_NEW(CDurangoApplicationContext);
#elif defined(PK_GDK)
	if (offscreen)
		outWindowContext = PK_NEW(COffscreenContext);
	else
		outWindowContext = PK_NEW(CGdkWindowContext);
#elif defined(PK_NX)
	if (offscreen)
		outWindowContext = PK_NEW(COffscreenContext);
	else
		outWindowContext = PK_NEW(CNXApplicationContext);
#else
	if (offscreen)
		outWindowContext = PK_NEW(COffscreenContext);
#endif

	if (api == RHI::GApi_Null)
	{
		outApiContext = null;
		outApiManager = PK_NEW(RHI::CNullApiManager);
	}
#if (PK_BUILD_WITH_VULKAN_SUPPORT != 0)
	else if (api == RHI::GApi_Vulkan)
	{
		outApiContext = PK_NEW(CVulkanContext);
		outApiManager = PK_NEW(RHI::CVulkanApiManager);
	}
#endif
#if (PK_BUILD_WITH_METAL_SUPPORT != 0)
	else if (api == RHI::GApi_Metal)
	{
		// We use a factory for metal because we cannot include the metal headers in cpp files (only in objc .mm files)
		outApiContext = MetalFactory::CreateContext();
		outApiManager = MetalFactory::CreateApiManager();
	}
#endif
#if (PK_BUILD_WITH_OGL_SUPPORT != 0)
	else if (api == RHI::GApi_OES)
	{
		outApiContext = PK_NEW(CGLContext(CGLContext::GL_OpenGLES));
		outApiManager = PK_NEW(RHI::COpenGLApiManager);
	}
	else if (api == RHI::GApi_OpenGL)
	{
		outApiContext = PK_NEW(CGLContext(CGLContext::GL_OpenGL));
		outApiManager = PK_NEW(RHI::COpenGLApiManager);
	}
#endif
#if	(PK_BUILD_WITH_ORBIS_SUPPORT != 0)
	else if (api == RHI::GApi_Orbis)
	{
		outWindowContext = PK_NEW(COrbisApplicationContext);
		outApiContext = PK_NEW(COrbisGraphicContext);
		outApiManager = PK_NEW(RHI::COrbisApiManager);
	}
#endif
#if	(PK_BUILD_WITH_UNKNOWN2_SUPPORT != 0)
	else if (api == RHI::GApi_UNKNOWN2)
	{
		outWindowContext = PK_NEW(CUNKNOWN2ApplicationContext);
		outApiContext = PK_NEW(CUNKNOWN2GraphicContext);
		outApiManager = PK_NEW(RHI::CUNKNOWN2ApiManager);
	}
#endif
#if	(PK_BUILD_WITH_D3D12_SUPPORT != 0)
	else if (api == RHI::GApi_D3D12)
	{
#	if defined(PK_DURANGO) || defined(PK_SCARLETT)
		outApiContext = PK_NEW(CD3D12DurangoGraphicContext);
#	else
		outApiContext = PK_NEW(CD3D12Context);
#	endif // defined(PK_DURANGO)
		outApiManager = PK_NEW(RHI::CD3D12ApiManager);
	}
#endif // (PK_BUILD_WITH_D3D12_SUPPORT != 0)
#if	(PK_BUILD_WITH_D3D11_SUPPORT != 0)
	else if (api == RHI::GApi_D3D11)
	{
# if		defined(PK_DURANGO)
		outApiContext = PK_NEW(CD3D11DurangoGraphicContext);
# else
		outApiContext = PK_NEW(CD3D11Context);
# endif
		outApiManager = PK_NEW(RHI::CD3D11ApiManager);
	}
#endif // (PK_BUILD_WITH_D3D11_SUPPORT != 0)
	else
	{
		return false;
	}
	return true;
}

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
