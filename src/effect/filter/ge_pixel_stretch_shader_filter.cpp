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
    // Non-finite values disable the stretch, same as the legacy path.
    if (!std::isfinite(left_) || !std::isfinite(top_) || !std::isfinite(right_) || !std::isfinite(bottom_)) {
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

    // Legacy parity: only right-angle canvases are stretched; missing geometry means an unknown transform, and a
    // snapshot with a single row or column has nothing to stretch. All of them still owe the caller a dst-sized image.
    if (!GE_EQ(canvasInfo_.mat.Get(Drawing::Matrix::SKEW_Y), 0.0f) ||
        GE_LE(canvasInfo_.geoWidth, 0.0f) || GE_LE(canvasInfo_.geoHeight, 0.0f) ||
        image->GetWidth() <= 1 || image->GetHeight() <= 1) {
        return EnsureDstSizedImage(canvas, image, dst);
    }

    auto surface = canvas.GetSurface();
    if (surface == nullptr || GE_LE(dst.GetWidth(), 0.0f) || GE_LE(dst.GetHeight(), 0.0f)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage canvas or dst invalid");
        return image;
    }

    if (isPercent_) {
        // Percent widths are relative to the node size, not to the clipped snapshot.
        Drawing::Rect nodeRect(0.0f, 0.0f, canvasInfo_.geoWidth, canvasInfo_.geoHeight);
        canvasInfo_.mat.MapRect(nodeRect, nodeRect);
        left_ *= nodeRect.GetWidth();
        right_ *= nodeRect.GetWidth();
        top_ *= nodeRect.GetHeight();
        bottom_ *= nodeRect.GetHeight();
    }

    auto tileMode = ToDrawingTileMode(tileMode_);
    return stretchType == StretchType::POSITIVE ? DrawStretchOut(surface, image, dst, tileMode)
                                                : DrawStretchIn(surface, image, src, tileMode);
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::EnsureDstSizedImage(Drawing::Canvas& canvas,
    const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst)
{
    const int32_t dstWidth = static_cast<int32_t>(std::ceil(dst.GetWidth()));
    const int32_t dstHeight = static_cast<int32_t>(std::ceil(dst.GetHeight()));
    auto surface = canvas.GetSurface();
    if (surface == nullptr || dstWidth <= 0 || dstHeight <= 0 ||
        (dstWidth == image->GetWidth() && dstHeight == image->GetHeight())) {
        return image;
    }
    auto dstSurface = surface->MakeSurface(dstWidth, dstHeight);
    if (dstSurface == nullptr) {
        return image;
    }
    Drawing::Matrix imageMat;
    imageMat.Translate(canvasInfo_.tranX - canvasInfo_.materialDst.GetLeft(),
        canvasInfo_.tranY - canvasInfo_.materialDst.GetTop());
    // DECAL keeps the area outside the snapshot transparent so the neighbours are not covered.
    return DrawOffscreen(dstSurface, image, Drawing::TileMode::DECAL, imageMat,
        Drawing::Rect(0.0f, 0.0f, static_cast<float>(dstWidth), static_cast<float>(dstHeight)));
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::CropTrailingEdge(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image)
{
    // Legacy clipped the snapshot by one pixel on the trailing edges; keep the -1s below in sync.
    int32_t width = image->GetWidth();
    int32_t height = image->GetHeight();
    auto croppedSurface = surface->MakeSurface(width - 1, height - 1);
    if (croppedSurface == nullptr) {
        return image;
    }
    Drawing::Matrix identity;
    return DrawOffscreen(croppedSurface, image, Drawing::TileMode::CLAMP, identity,
        Drawing::Rect(0.0f, 0.0f, width - 1, height - 1));
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchOut(Drawing::Surface* surface,
    const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst, Drawing::TileMode tileMode)
{
    int32_t width = static_cast<int32_t>(std::ceil(dst.GetWidth()));
    int32_t height = static_cast<int32_t>(std::ceil(dst.GetHeight()));
    auto offscreenSurface = surface->MakeSurface(width, height);
    if (offscreenSurface == nullptr) {
        return image;
    }
    // The snapshot starts where it was captured, not at the node's left edge. The cached dst keeps its size only,
    // so neither dst nor left_ can supply that offset.
    Drawing::Matrix imageMat;
    imageMat.Translate(
        canvasInfo_.tranX - canvasInfo_.materialDst.GetLeft(), canvasInfo_.tranY - canvasInfo_.materialDst.GetTop());
    // Legacy parity: the original drawable sampled the content without its last row and column, and left the
    // outermost row and column of the visible rect unpainted.
    auto sourceImage = CropTrailingEdge(surface, image);
    return DrawOffscreen(
        offscreenSurface, sourceImage, tileMode, imageMat, Drawing::Rect(0.0f, 0.0f, width - 1, height - 1));
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchIn(
    Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image,
    const Drawing::Rect& src, Drawing::TileMode tileMode)
{
    // The legacy drawable's bounds lost their last row and column, and the scale ratio used that shrunk size.
    float paintedW = src.GetWidth() - 1.0f;
    float paintedH = src.GetHeight() - 1.0f;
    float scaledW = paintedW + left_ + right_;
    float scaledH = paintedH + top_ + bottom_;
    if (GE_LE(scaledW, 0.0f) || GE_LE(scaledH, 0.0f)) {
        return image;
    }
    float scaleX = paintedW > 0.f ? scaledW / paintedW : 1.f;
    float scaleY = paintedH > 0.f ? scaledH / paintedH : 1.f;
    int32_t width = static_cast<int32_t>(std::ceil(src.GetWidth()));
    int32_t height = static_cast<int32_t>(std::ceil(src.GetHeight()));
    auto offscreenSurface = surface->MakeSurface(width, height);
    if (offscreenSurface == nullptr) {
        return image;
    }
    Drawing::Matrix imageMat;
    imageMat.SetScaleTranslate(scaleX, scaleY, -left_, -top_);
    auto sourceImage = CropTrailingEdge(surface, image);
    return DrawOffscreen(
        offscreenSurface, sourceImage, tileMode, imageMat, Drawing::Rect(0.0f, 0.0f, width - 1, height - 1));
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawOffscreen(
    const std::shared_ptr<Drawing::Surface>& offscreenSurface, const std::shared_ptr<Drawing::Image>& image,
    Drawing::TileMode tileMode, const Drawing::Matrix& imageMat, const Drawing::Rect& paintedRect)
{
    auto offscreenCanvas = offscreenSurface->GetCanvas();
    if (offscreenCanvas == nullptr) {
        return image;
    }
    // Legacy parity: the legacy drawable used the default sampling options (NEAREST).
    Drawing::SamplingOptions samplingOptions;
    auto shader = Drawing::ShaderEffect::CreateImageShader(*image, tileMode, tileMode, samplingOptions, imageMat);
    Drawing::Brush brush;
    brush.SetShaderEffect(shader);
    brush.SetBlendMode(Drawing::BlendMode::SRC);
    offscreenCanvas->AttachBrush(brush);
    offscreenCanvas->DrawRect(paintedRect);
    offscreenCanvas->DetachBrush();
    return offscreenSurface->GetImageSnapshot();
}

} // namespace Rosen
} // namespace OHOS