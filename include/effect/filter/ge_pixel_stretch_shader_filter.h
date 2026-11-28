/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#ifndef GRAPHICS_EFFECT_GE_PIXEL_STRETCH_SHADER_FILTER_H
#define GRAPHICS_EFFECT_GE_PIXEL_STRETCH_SHADER_FILTER_H

#include <memory>

#include "draw/canvas.h"
#include "ge_common.h"
#include "ge_filter_type_info.h"
#include "ge_shader_filter.h"
#include "ge_visual_effect.h"
#include "image/image.h"

#include "utils/rect.h"

namespace OHOS {
namespace Rosen {

class GE_EXPORT GEPixelStretchShaderFilter : public GEShaderFilter {
public:
    GE_EXPORT GEPixelStretchShaderFilter(const Drawing::GEPixelStretchShaderFilterParams& params);
    GEPixelStretchShaderFilter(const GEPixelStretchShaderFilter&) = delete;
    GEPixelStretchShaderFilter& operator=(const GEPixelStretchShaderFilter&) = delete;
    GEPixelStretchShaderFilter(GEPixelStretchShaderFilter&&) = delete;
    GEPixelStretchShaderFilter& operator=(GEPixelStretchShaderFilter&&) = delete;
    ~GEPixelStretchShaderFilter() override = default;

    DECLARE_GEFILTER_TYPEFUNC(GEPixelStretchShaderFilter, Drawing::GEPixelStretchShaderFilterParams);

    GE_EXPORT std::shared_ptr<Drawing::Image> OnProcessImage(Drawing::Canvas& canvas,
        const std::shared_ptr<Drawing::Image> image, const Drawing::Rect& src, const Drawing::Rect& dst) override;

private:
    bool ResolvePixelStretch(Vector4f& pixelStretch) const;
    Drawing::TileMode ToDrawingTileMode(int32_t tileMode) const;
    Drawing::Matrix CalcInverseRotateMatrix(const Drawing::Matrix& transMat, const Drawing::Rect& bounds) const;
    std::shared_ptr<Drawing::Image> DrawPixelStretch(Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst, const Drawing::Rect& bounds,
        const Drawing::Rect& scaledBounds, const Vector4f& pixelStretch, Drawing::Matrix& inverseMat) const;

    float left_ = 0.0f;
    float top_ = 0.0f;
    float right_ = 0.0f;
    float bottom_ = 0.0f;
    int32_t tileMode_ = 0;
    bool isPercent_ = false;
};

} // namespace Rosen
} // namespace OHOS

#endif // GRAPHICS_EFFECT_GE_PIXEL_STRETCH_SHADER_FILTER_H