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

enum class StretchType {
    INVALID,
    POSITIVE,
    NEGATIVE,
};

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
    // Accumulates one band into the device-space side its outward direction points at.
    struct DeviceBands {
        float left = 0.0f;
        float right = 0.0f;
        float top = 0.0f;
        float bottom = 0.0f;

        void AddBand(float amount, float directionX, float directionY);
    };
    bool ValidateInput(const std::shared_ptr<Drawing::Image>& image) const;
    // Invalid stretch (all zero or mixed signs): return input unchanged.
    StretchType GetStretchType(const DeviceBands& bands) const;
    Drawing::TileMode ToDrawingTileMode(int32_t tileMode) const;
    // Node-space edges -> device-space edges. Percent factors are relative to the node size, and the local +/-x and
    // +/-y directions are mapped through the canvas matrix so scale, mirroring and 90/270 rotations keep the band on
    // the matching screen side. The snapshot itself is handed over in device pixels.
    DeviceBands ConvertBandsToDeviceSpace() const;
    // Positive stretch: render into dst-sized offscreen and extend edges.
    std::shared_ptr<Drawing::Image> DrawStretchOut(Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst, Drawing::TileMode tileMode);
    // Negative stretch: scale into src-sized offscreen and fill edges by TileMode.
    std::shared_ptr<Drawing::Image> DrawStretchIn(Drawing::Canvas& canvas, Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& src, const Drawing::Rect& dst,
        Drawing::TileMode tileMode, const DeviceBands& bands);
    std::shared_ptr<Drawing::Image> DrawOffscreen(const std::shared_ptr<Drawing::Surface>& offscreenSurface,
        const std::shared_ptr<Drawing::Image>& image, Drawing::TileMode tileMode, const Drawing::Matrix& imageMat,
        const Drawing::Rect& paintedRect);
    // Early-out paths still have to hand back a dst-sized image, otherwise the caller upscales the snapshot.
    std::shared_ptr<Drawing::Image> EnsureDstSizedImage(Drawing::Canvas& canvas,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst);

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