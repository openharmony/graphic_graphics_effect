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

#ifndef GRAPHICS_EFFECT_GE_TRACE3D_H
#define GRAPHICS_EFFECT_GE_TRACE3D_H

#include <string>
#include <memory>

namespace OHOS {
namespace Rosen {
class GEShaderFilter;
} // namespace Rosen
} // namespace OHOS

struct TRACE3D_CORE_API_TABLE;

const TRACE3D_CORE_API_TABLE* GETrace3DCoreInit();

void GETrace3DDebugScopeTrackShaderFilter(
    const TRACE3D_CORE_API_TABLE* trace3dApi, const OHOS::Rosen::GEShaderFilter& filter);

#endif // GRAPHICS_EFFECT_GE_TRACE3D_H
