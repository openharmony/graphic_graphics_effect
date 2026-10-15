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
    bool ValidateInput(const std::shared_ptr<Drawing::Image>& image) const;
    // 拉伸量无效（全零或正负混合）时无需处理，原样返回
    bool IsStretchInvalid() const;
    Drawing::TileMode ToDrawingTileMode(int32_t tileMode) const;
    // 正向拉伸：offscreen 取输出域尺寸，图像平移锚定后在四周做边缘延伸
    std::shared_ptr<Drawing::Image> DrawStretchOut(Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& src,
        const Drawing::Rect& dst, Drawing::TileMode tileMode);
    // 负值收缩：offscreen 取 src 尺寸，图像缩放后锚定，四周按 TileMode 填充
    std::shared_ptr<Drawing::Image> DrawStretchIn(Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& src,
        const Drawing::Rect& dst, Drawing::TileMode tileMode);
    // 链式场景前级输出可能大于 src（内容锚定左上角），裁剪回 src 尺寸
    std::shared_ptr<Drawing::Image> CropImage(Drawing::Surface* surface,
        const std::shared_ptr<Drawing::Image>& image, float width, float height);
    // 在离屏 surface 上按矩阵绘制图像并返回快照
    std::shared_ptr<Drawing::Image> DrawOffscreen(const std::shared_ptr<Drawing::Surface>& offscreenSurface,
        const std::shared_ptr<Drawing::Image>& image, Drawing::TileMode tileMode, const Drawing::Matrix& imageMat);

    float left_ = 0.0f;
    float top_ = 0.0f;
    float right_ = 0.0f;
    float bottom_ = 0.0f;
    int32_t tileMode_ = 0;
    int32_t isPercent_ = 0;

    static constexpr float EPS = 1e-5f;
};

} // namespace Rosen
} // namespace OHOS

#endif // GRAPHICS_EFFECT_GE_PIXEL_STRETCH_SHADER_FILTER_H