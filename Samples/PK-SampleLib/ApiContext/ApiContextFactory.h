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
// Allocates the window/offscreen context, the API context and the API manager for the current platform.

bool	CreateApiContext(RHI::EGraphicalApi api, bool offscreen, PAbstractWindowContext &outWindowContext, PApiContext &outApiContext, RHI::PApiManager &outApiManager);

//----------------------------------------------------------------------------
__PK_SAMPLE_API_END
