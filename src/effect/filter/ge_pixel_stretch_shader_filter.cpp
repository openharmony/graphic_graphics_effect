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

#include "ge_pixel_stretch_shader_filter.h"

#include <cmath>

#include "draw/surface.h"
#include "ge_log.h"

namespace OHOS {
namespace Rosen {

GEPixelStretchShaderFilter::GEPixelStretchShaderFilter(const Drawing::GEPixelStretchShaderFilterParams& params)
    : left_(params.left), top_(params.top), right_(params.right), bottom_(params.bottom), tileMode_(params.tileMode),
      isPercent_(params.isPercent)
{
    if (std::isinf(left_) || std::isinf(top_) || std::isinf(right_) || std::isinf(bottom_)) {
        left_ = top_ = right_ = bottom_ = 0.0f;
    }
}

bool GEPixelStretchShaderFilter::ValidateInput(const std::shared_ptr<Drawing::Image>& image) const
{
    if (!image || image->GetWidth() == 0 || image->GetHeight() == 0) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage image error");
        return false;
    }
    return true;
}

bool GEPixelStretchShaderFilter::IsStretchInvalid() const
{
    bool allZero = std::abs(left_) < EPS && std::abs(top_) < EPS &&
        std::abs(right_) < EPS && std::abs(bottom_) < EPS;
    if (allZero) {
        return true;
    }
    bool hasPositive = left_ > EPS || top_ > EPS || right_ > EPS || bottom_ > EPS;
    bool hasNegative = left_ < -EPS || top_ < -EPS || right_ < -EPS || bottom_ < -EPS;
    return hasPositive && hasNegative;
}

Drawing::TileMode GEPixelStretchShaderFilter::ToDrawingTileMode(int32_t tileMode) const
{
    switch (tileMode) {
        case static_cast<int32_t>(Drawing::TileMode::CLAMP):
            return Drawing::TileMode::CLAMP;
        case static_cast<int32_t>(Drawing::TileMode::REPEAT):
            return Drawing::TileMode::REPEAT;
        case static_cast<int32_t>(Drawing::TileMode::MIRROR):
            return Drawing::TileMode::MIRROR;
        case static_cast<int32_t>(Drawing::TileMode::DECAL):
            return Drawing::TileMode::DECAL;
        default:
            return Drawing::TileMode::CLAMP;
    }
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::OnProcessImage(Drawing::Canvas& canvas,
    const std::shared_ptr<Drawing::Image> image, const Drawing::Rect& src, const Drawing::Rect& dst)
{
    if (!ValidateInput(image)) {
        return nullptr;
    }

    if (IsStretchInvalid()) {
        return image;
    }
    bool isStretchOut = left_ > EPS || top_ > EPS || right_ > EPS || bottom_ > EPS;

    auto surface = canvas.GetSurface();
    if (surface == nullptr) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage surface null");
        return image;
    }

    if (!dst.IsValid() || dst.GetWidth() <= 0 || dst.GetHeight() <= 0) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage invalid dst");
        return image;
    }

    float srcW = src.GetWidth();
    float srcH = src.GetHeight();
    if (srcW <= 0 || srcH <= 0) {
        return image;
    }

    if (isPercent_ != 0) {
        left_ *= srcW;
        top_ *= srcH;
        right_ *= srcW;
        bottom_ *= srcH;
    }

    auto tileMode = ToDrawingTileMode(tileMode_);
    // 链式场景：前级 filter（如 blur）的输出 image 尺寸可能大于 src（内容锚定左上角），
    // 直接按 src 尺寸语义拉伸会把超出部分推出画布（右/下被裁）。先裁剪回 src 尺寸，
    // 拉伸所需的边缘延伸由本 filter 的 TileMode 从内容边缘重新生成。
    // 单独使用时 image 即 src 尺寸，不触发裁剪，路径与原始实现完全一致。
    auto srcImage = image;
    if (image->GetWidth() > static_cast<int>(std::ceil(srcW)) ||
        image->GetHeight() > static_cast<int>(std::ceil(srcH))) {
        srcImage = CropImage(surface, image, srcW, srcH);
    }
    if (isStretchOut) {
        return DrawStretchOut(surface, srcImage, src, dst, tileMode);
    }
    return DrawStretchIn(surface, srcImage, src, dst, tileMode);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::CropImage(Drawing::Surface* surface,
    const std::shared_ptr<Drawing::Image>& image, float width, float height)
{
    auto cropSurface = surface->MakeSurface(static_cast<int>(std::ceil(width)),
        static_cast<int>(std::ceil(height)));
    if (cropSurface == nullptr || cropSurface->GetCanvas() == nullptr) {
        return image;
    }
    Drawing::Rect cropRect(0.f, 0.f, width, height);
    Drawing::SamplingOptions samplingOptions(Drawing::FilterMode::LINEAR);
    cropSurface->GetCanvas()->DrawImageRect(*image, cropRect, cropRect, samplingOptions);
    return cropSurface->GetImageSnapshot();
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchOut(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image,
    const Drawing::Rect& src, const Drawing::Rect& dst, Drawing::TileMode tileMode)
{
    auto offscreenSurface = surface->MakeSurface(static_cast<int>(std::ceil(dst.GetWidth())),
        static_cast<int>(std::ceil(dst.GetHeight())));
    if (offscreenSurface == nullptr) {
        return image;
    }
    // src 区域在输出域中的相对偏移；单独使用时恰为 (left_, top_)，与原实现等价
    Drawing::Matrix imageMat;
    imageMat.Translate(left_, top_);
    return DrawOffscreen(offscreenSurface, image, tileMode, imageMat);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchIn(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image,
    const Drawing::Rect& src, const Drawing::Rect& dst, Drawing::TileMode tileMode)
{
    float srcW = src.GetWidth();
    float srcH = src.GetHeight();
    if (srcW <= 0.f || srcH <= 0.f) {
        return image;
    }
    float scaledW = srcW + left_ + right_;
    float scaledH = srcH + top_ + bottom_;
    if (scaledW <= 0.f || scaledH <= 0.f) {
        return image;
    }
    // 三元防护确保除数非零
    float scaleX = srcW > 0.f ? scaledW / srcW : 1.f;
    float scaleY = srcH > 0.f ? scaledH / srcH : 1.f;
    auto offscreenSurface = surface->MakeSurface(static_cast<int>(std::ceil(srcW)),
        static_cast<int>(std::ceil(srcH)));
    if (offscreenSurface == nullptr) {
        return image;
    }
    Drawing::Matrix imageMat;
    imageMat.SetScaleTranslate(scaleX, scaleY, -left_, -top_);
    return DrawOffscreen(offscreenSurface, image, tileMode, imageMat);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawOffscreen(
    const std::shared_ptr<Drawing::Surface>& offscreenSurface, const std::shared_ptr<Drawing::Image>& image,
    Drawing::TileMode tileMode, const Drawing::Matrix& imageMat)
{
    auto offscreenCanvas = offscreenSurface->GetCanvas();
    if (offscreenCanvas == nullptr) {
        return image;
    }
    Drawing::SamplingOptions samplingOptions(Drawing::FilterMode::LINEAR);
    auto shader = Drawing::ShaderEffect::CreateImageShader(*image, tileMode, tileMode, samplingOptions, imageMat);
    Drawing::Brush brush;
    brush.SetShaderEffect(shader);
    brush.SetBlendMode(Drawing::BlendMode::SRC);
    offscreenCanvas->DrawBackground(brush);
    return offscreenSurface->GetImageSnapshot();
}

} // namespace Rosen
} // namespace OHOS