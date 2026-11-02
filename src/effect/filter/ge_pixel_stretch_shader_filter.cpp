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

StretchType GEPixelStretchShaderFilter::GetStretchType() const
{
    if (GE_EQ(left_, 0.0f) && GE_EQ(top_, 0.0f) && GE_EQ(right_, 0.0f) && GE_EQ(bottom_, 0.0f)) {
        return StretchType::INVALID;
    }
    bool hasPositive = GE_GNE(left_, 0.0f) || GE_GNE(top_, 0.0f) || GE_GNE(right_, 0.0f) || GE_GNE(bottom_, 0.0f);
    bool hasNegative = GE_LNE(left_, 0.0f) || GE_LNE(top_, 0.0f) || GE_LNE(right_, 0.0f) || GE_LNE(bottom_, 0.0f);
    if (hasPositive && hasNegative) {
        return StretchType::INVALID;
    }
    return hasPositive ? StretchType::POSITIVE : StretchType::NEGATIVE;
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

    auto stretchType = GetStretchType();
    if (stretchType == StretchType::INVALID) {
        return image;
    }
    bool isStretchOut = stretchType == StretchType::POSITIVE;

    auto surface = canvas.GetSurface();
    if (surface == nullptr) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage surface null");
        return image;
    }

    if (GE_LE(dst.GetWidth(), 0.0f) || GE_LE(dst.GetHeight(), 0.0f)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage invalid dst");
        return image;
    }

    float srcW = src.GetWidth();
    float srcH = src.GetHeight();
    if (GE_LE(srcW, 0.0f) || GE_LE(srcH, 0.0f)) {
        return image;
    }

    // The legacy drawable shrank the snapshot by one pixel and skipped the stretch when that left an empty rect.
    if (image->GetWidth() <= 1 || image->GetHeight() <= 1) {
        return image;
    }

    if (isPercent_) {
        left_ *= srcW;
        top_ *= srcH;
        right_ *= srcW;
        bottom_ *= srcH;
    }

    auto tileMode = ToDrawingTileMode(tileMode_);
    // Keep the source region identical to the legacy drawable, which lost the last row and column of the content.
    auto sourceImage = CropTrailingEdge(surface, image);
    if (isStretchOut) {
        return DrawStretchOut(surface, sourceImage, src, dst, tileMode);
    }
    return DrawStretchIn(surface, sourceImage, src, dst, tileMode);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::CropTrailingEdge(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image)
{
    // The legacy drawable treated the snapshot's right and bottom edges as inclusive, so the last row and column never
    // reached the shader; crop the same pixel to keep the stretched band colors identical.
    constexpr int32_t droppedEdge = 1;
    int32_t width = image->GetWidth();
    int32_t height = image->GetHeight();
    auto croppedSurface = surface->MakeSurface(width - droppedEdge, height - droppedEdge);
    if (croppedSurface == nullptr) {
        return image;
    }
    Drawing::Matrix identity;
    return DrawOffscreen(croppedSurface, image, Drawing::TileMode::CLAMP, identity);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchOut(Drawing::Surface* surface,
    const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& src, const Drawing::Rect& dst,
    Drawing::TileMode tileMode)
{
    auto offscreenSurface =
        surface->MakeSurface(static_cast<int>(std::ceil(dst.GetWidth())), static_cast<int>(std::ceil(dst.GetHeight())));
    if (offscreenSurface == nullptr) {
        return image;
    }
    // The host rounds the destination rect to whole pixels, so round the offset too or the content drifts.
    Drawing::Matrix imageMat;
    imageMat.Translate(std::round(left_), std::round(top_));
    return DrawOffscreen(offscreenSurface, image, tileMode, imageMat);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchIn(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image,
    const Drawing::Rect& src, const Drawing::Rect& dst, Drawing::TileMode tileMode)
{
    float srcW = src.GetWidth();
    float srcH = src.GetHeight();
    float scaledW = srcW + left_ + right_;
    float scaledH = srcH + top_ + bottom_;
    if (GE_LE(scaledW, 0.0f) || GE_LE(scaledH, 0.0f)) {
        return image;
    }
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