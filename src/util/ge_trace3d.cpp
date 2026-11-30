/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "util/ge_trace3d.h"

#include "effect/filter/ge_shader_filter.h"

#include <cinttypes>
#include <mutex>

#ifndef TRACE3D_CORE_API_NO_NAMESPACE
#define TRACE3D_CORE_API_NO_NAMESPACE
#endif
#define TRACE3D_CORE_API_INIT() GETrace3DCoreInit()
#include "trace3d_api_core.h"

#ifdef GE_OHOS
#include "parameters.h"
#endif

const TRACE3D_CORE_API_TABLE* GETrace3DCoreInit()
{
    static const TRACE3D_CORE_API_TABLE *apiTablePtr = nullptr;
    static std::once_flag initFlag;
    std::call_once(initFlag, []() {
#ifdef GE_OHOS
        if (OHOS::system::GetParameter(TRACE3D_PROFILER_ENABLED_PARAM, "0") == "1" ||
            OHOS::system::GetParameter(TRACE3D_PROFILER_ENABLED_PARAM_PERSIST, "0") == "1") {
            apiTablePtr = TRACE3D_CoreInitImpl();
        }
#endif
    });
    return apiTablePtr;
}

void GETrace3DDebugScopeTrackShaderFilter(
    const TRACE3D_CORE_API_TABLE* trace3dApi, const OHOS::Rosen::GEShaderFilter& filter)
{
    if (!trace3dApi) {
        return;
    }
    const Trace3DCoreDebugStringParamKey filterTypeKey =
        static_cast<Trace3DCoreDebugStringParamKey>(filter.Type());

    // Track GE Filter Type Name (update dictionary in global Debug Scope if needed)
    const char *filterName = nullptr;
    auto retCode = trace3dApi->DebugTracePoolGlobalGetStringParam(TRACE3D_DEBUG_TAG_POOL_GPU_ZONE,
        TRACE3D_CORE_DEBUG_STRING_PARAM_WM_GE_FILTER_NAME, filterTypeKey, &filterName);
    if (retCode == trace3d::api::RET_SUCCESS && !filterName) {
        trace3dApi->DebugTracePoolGlobalSetStringParam(TRACE3D_DEBUG_TAG_POOL_GPU_ZONE,
            TRACE3D_CORE_DEBUG_STRING_PARAM_WM_GE_FILTER_NAME, filterTypeKey, filter.TypeName().data());
    }

    // Track current GE Filter Type (update current Debug Scope)
    Trace3DCoreDebugTagParamValue dbgParam{};
    dbgParam.type = TRACE3D_CORE_DEBUG_TAG_PARAM_WM_GE_FILTER;
    dbgParam.wmGEFilter.id = static_cast<uint64_t>(filterTypeKey);
    trace3dApi->DebugTracePoolGroupSetWithParam(TRACE3D_DEBUG_TAG_POOL_GPU_ZONE,
        nullptr, &dbgParam);
}
