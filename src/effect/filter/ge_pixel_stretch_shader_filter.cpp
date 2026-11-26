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

#include <algorithm>
#include <cmath>
#include <limits>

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

StretchType GEPixelStretchShaderFilter::GetStretchType(const DeviceBands& bands) const
{
    if (GE_EQ(bands.left, 0.0f) && GE_EQ(bands.top, 0.0f) &&
        GE_EQ(bands.right, 0.0f) && GE_EQ(bands.bottom, 0.0f)) {
        return StretchType::INVALID;
    }
    bool hasPositive = GE_GNE(bands.left, 0.0f) || GE_GNE(bands.top, 0.0f) ||
                       GE_GNE(bands.right, 0.0f) || GE_GNE(bands.bottom, 0.0f);
    bool hasNegative = GE_LNE(bands.left, 0.0f) || GE_LNE(bands.top, 0.0f) ||
                       GE_LNE(bands.right, 0.0f) || GE_LNE(bands.bottom, 0.0f);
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

GEPixelStretchShaderFilter::DeviceBands GEPixelStretchShaderFilter::ConvertBandsToDeviceSpace() const
{
    float nodeLeft = left_;
    float nodeRight = right_;
    float nodeTop = top_;
    float nodeBottom = bottom_;
    if (isPercent_) {
        // A percent factor is relative to the node size, not to the clipped snapshot.
        nodeLeft *= canvasInfo_.geoWidth;
        nodeRight *= canvasInfo_.geoWidth;
        nodeTop *= canvasInfo_.geoHeight;
        nodeBottom *= canvasInfo_.geoHeight;
    }

    // The canvas matrix turns a node-local direction into a device direction:
    //   local +x  ->  (xAxisInDeviceX, xAxisInDeviceY)
    //   local +y  ->  (yAxisInDeviceX, yAxisInDeviceY)
    // A plain 2x scale gives (2, 0) / (0, 2), a 90 degree rotation gives (0, 1) / (-1, 0), a mirror flips a sign.
    const auto& matrix = canvasInfo_.mat;
    const float xAxisInDeviceX = matrix.Get(Drawing::Matrix::SCALE_X);
    const float xAxisInDeviceY = matrix.Get(Drawing::Matrix::SKEW_Y);
    const float yAxisInDeviceX = matrix.Get(Drawing::Matrix::SKEW_X);
    const float yAxisInDeviceY = matrix.Get(Drawing::Matrix::SCALE_Y);

    DeviceBands bands;
    bands.AddBand(nodeRight, xAxisInDeviceX, xAxisInDeviceY);     // right band grows along local +x
    bands.AddBand(nodeLeft, -xAxisInDeviceX, -xAxisInDeviceY);    // left band grows along local -x
    bands.AddBand(nodeBottom, yAxisInDeviceX, yAxisInDeviceY);    // bottom band grows along local +y
    bands.AddBand(nodeTop, -yAxisInDeviceX, -yAxisInDeviceY);     // top band grows along local -y

    return bands;
}

void GEPixelStretchShaderFilter::DeviceBands::AddBand(float amount, float directionX, float directionY)
{
    // The direction is a matrix axis: normalize it before comparing, or an absolute tolerance would pick the wrong
    // axis or side. A negative amount still means shrink, so only the side it lands on changes here.
    const float dirLen2 = directionX * directionX + directionY * directionY;
    const float invLen = 1.0f / std::sqrt(std::max(dirLen2, std::numeric_limits<float>::min()));
    const float unitX = directionX * invLen;
    const float unitY = directionY * invLen;
    if (GE_GE(std::abs(unitX), std::abs(unitY))) {
        const float axisLength = std::abs(directionX);
        if (GE_GNE(unitX, 0.0f)) {
            right += amount * axisLength;
        } else {
            left += amount * axisLength;
        }
        return;
    }
    const float axisLength = std::abs(directionY);
    if (GE_GNE(unitY, 0.0f)) {
        bottom += amount * axisLength;
    } else {
        top += amount * axisLength;
    }
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::OnProcessImage(Drawing::Canvas& canvas,
    const std::shared_ptr<Drawing::Image> image, const Drawing::Rect& src, const Drawing::Rect& dst)
{
    if (!ValidateInput(image)) {
        return nullptr;
    }

    // A right angle keeps the node axes on the screen axes: 0/180 degrees leave the sin terms at zero, 90/270
    // degrees leave the cos terms at zero. Any other angle would need a resample back into the node axes.
    const auto& matrix = canvasInfo_.mat;
    const auto scaleX = matrix.Get(Drawing::Matrix::SCALE_X);
    const auto scaleY = matrix.Get(Drawing::Matrix::SCALE_Y);
    const auto skewX = matrix.Get(Drawing::Matrix::SKEW_X);
    const auto skewY = matrix.Get(Drawing::Matrix::SKEW_Y);
    const bool axisAligned = (GE_EQ(skewX, 0.0f) && GE_EQ(skewY, 0.0f)) ||
                             (GE_EQ(scaleX, 0.0f) && GE_EQ(scaleY, 0.0f));
    if (!axisAligned || GE_LE(canvasInfo_.geoWidth, 0.0f) || GE_LE(canvasInfo_.geoHeight, 0.0f)) {
        return EnsureDstSizedImage(canvas, image, dst);
    }

    auto surface = canvas.GetSurface();
    if (surface == nullptr || GE_LE(dst.GetWidth(), 0.0f) || GE_LE(dst.GetHeight(), 0.0f)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage canvas or dst invalid");
        return image;
    }

    const auto bands = ConvertBandsToDeviceSpace();

    // Classify on device pixels: a small percent factor becomes a real stretch once multiplied by the node size.
    auto stretchType = GetStretchType(bands);
    if (stretchType == StretchType::INVALID) {
        return EnsureDstSizedImage(canvas, image, dst);
    }

    auto tileMode = ToDrawingTileMode(tileMode_);
    if (stretchType == StretchType::POSITIVE) {
        return DrawStretchOut(surface, image, dst, tileMode);
    }
    return DrawStretchIn(canvas, surface, image, src, dst, tileMode, bands);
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
    return DrawOffscreen(
        offscreenSurface, image, tileMode, imageMat, Drawing::Rect(0.0f, 0.0f, width, height));
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawStretchIn(
    Drawing::Canvas& canvas, Drawing::Surface* surface, const std::shared_ptr<Drawing::Image>& image,
    const Drawing::Rect& src, const Drawing::Rect& dst, Drawing::TileMode tileMode, const DeviceBands& bands)
{
    // The snapshot already lost its last row and column, and the scale ratio uses that shrunk size.
    float paintedW = src.GetWidth();
    float paintedH = src.GetHeight();
    float scaledW = paintedW + bands.left + bands.right;
    float scaledH = paintedH + bands.top + bands.bottom;
    if (GE_LE(scaledW, 0.0f) || GE_LE(scaledH, 0.0f)) {
        return EnsureDstSizedImage(canvas, image, dst);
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
    imageMat.SetScaleTranslate(scaleX, scaleY, -bands.left, -bands.top);
    return DrawOffscreen(
        offscreenSurface, image, tileMode, imageMat, Drawing::Rect(0.0f, 0.0f, width, height));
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