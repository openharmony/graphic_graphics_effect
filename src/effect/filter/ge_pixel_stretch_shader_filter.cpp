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

#include "draw/color.h"
#include "draw/surface.h"
#include "ge_log.h"

namespace OHOS {
namespace Rosen {
GEPixelStretchShaderFilter::GEPixelStretchShaderFilter(const Drawing::GEPixelStretchShaderFilterParams& params)
    : left_(params.left), top_(params.top), right_(params.right), bottom_(params.bottom), tileMode_(params.tileMode),
      isPercent_(params.isPercent)
{}

bool GEPixelStretchShaderFilter::ResolvePixelStretch(Vector4f& pixelStretch) const
{
    if (GE_LE(canvasInfo_.geoWidth, 0.0f) || GE_LE(canvasInfo_.geoHeight, 0.0f)) {
        return false;
    }
    pixelStretch = isPercent_
        ? Vector4f(left_ * canvasInfo_.geoWidth, top_ * canvasInfo_.geoHeight,
            right_ * canvasInfo_.geoWidth, bottom_ * canvasInfo_.geoHeight)
        : Vector4f(left_, top_, right_, bottom_);
    if (!std::isfinite(pixelStretch.x_) || !std::isfinite(pixelStretch.y_) ||
        !std::isfinite(pixelStretch.z_) || !std::isfinite(pixelStretch.w_)) {
        return false;
    }
    constexpr static float EPS = 1e-5f;
    // parameter check: near zero
    if (std::abs(pixelStretch.x_) < EPS && std::abs(pixelStretch.y_) < EPS &&
        std::abs(pixelStretch.z_) < EPS && std::abs(pixelStretch.w_) < EPS) {
        return false;
    }
    // parameter check: all >= 0 or all <= 0
    return (pixelStretch.x_ < EPS && pixelStretch.y_ < EPS &&
            pixelStretch.z_ < EPS && pixelStretch.w_ < EPS) ||
           (pixelStretch.x_ > -EPS && pixelStretch.y_ > -EPS &&
            pixelStretch.z_ > -EPS && pixelStretch.w_ > -EPS);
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
    if (!image || image->GetWidth() == 0 || image->GetHeight() == 0) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage image error");
        return nullptr;
    }
    Vector4f pixelStretch;
    if (!ResolvePixelStretch(pixelStretch)) {
        return image;
    }
    auto surface = canvas.GetSurface();
    if (surface == nullptr || GE_LE(dst.GetWidth(), 0.0f) || GE_LE(dst.GetHeight(), 0.0f)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage canvas or dst invalid");
        return image;
    }

    /*  Calculates the relative coordinates of the clipbounds
        with respect to the origin of the current canvas coordinates */
    Drawing::Matrix worldToLocalMat;
    if (!canvasInfo_.mat.Invert(worldToLocalMat)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage get invert matrix failed.");
        return image;
    }
    Drawing::Rect localClipBounds;
    Drawing::Rect fClipBounds(canvasInfo_.tranX, canvasInfo_.tranY,
        canvasInfo_.tranX + image->GetWidth(), canvasInfo_.tranY + image->GetHeight());
    if (!worldToLocalMat.MapRect(localClipBounds, fClipBounds)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage map rect failed.");
        return image;
    }
    Drawing::Rect bounds(0.0f, 0.0f, canvasInfo_.geoWidth, canvasInfo_.geoHeight);
    if (!bounds.Intersect(localClipBounds)) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage intersect clipbounds failed");
        return image;
    }

    auto scaledBounds = Drawing::Rect(bounds.GetLeft() - pixelStretch.x_, bounds.GetTop() - pixelStretch.y_,
        bounds.GetRight() + pixelStretch.z_, bounds.GetBottom() + pixelStretch.w_);
    if (!scaledBounds.IsValid() || !bounds.IsValid() || !fClipBounds.IsValid()) {
        LOGE("GEPixelStretchShaderFilter::OnProcessImage invalid scaled bounds");
        return image;
    }

    auto transMat = canvasInfo_.mat;
    /* transMat.getSkewY() is the sin of the rotation angle(sin0 = 0,sin90 =1 sin180 = 0,sin270 = -1),
        if transMat.getSkewY() is not 0 or -1 or 1,the rotation angle is not a multiple of 90,not Stretch*/
    auto skewY = transMat.Get(Drawing::Matrix::SKEW_Y);
    if (!GE_EQ(skewY, 0.f) && !GE_EQ(skewY, 1.f) && !GE_EQ(skewY, -1.f)) {
        LOGD("rotate degree is not 0 or 90 or 180 or 270,return.");
        return image;
    }
    Drawing::Matrix inverseMat = CalcInverseRotateMatrix(transMat, bounds);
    return DrawPixelStretch(surface, image, dst, bounds, scaledBounds, pixelStretch, inverseMat);
}

Drawing::Matrix GEPixelStretchShaderFilter::CalcInverseRotateMatrix(
    const Drawing::Matrix& transMat, const Drawing::Rect& bounds) const
{
    Drawing::Matrix inverseMat;
    Drawing::Matrix rotateMat;
    rotateMat.SetScale(transMat.Get(Drawing::Matrix::SCALE_X), transMat.Get(Drawing::Matrix::SCALE_Y));
    rotateMat.Set(Drawing::Matrix::SKEW_X, transMat.Get(Drawing::Matrix::SKEW_X));
    rotateMat.Set(Drawing::Matrix::SKEW_Y, transMat.Get(Drawing::Matrix::SKEW_Y));
    rotateMat.PreTranslate(-bounds.GetLeft(), -bounds.GetTop());
    rotateMat.PostTranslate(bounds.GetLeft(), bounds.GetTop());

    Drawing::Rect transBounds;
    rotateMat.MapRect(transBounds, bounds);
    rotateMat.Set(Drawing::Matrix::TRANS_X, bounds.GetLeft() - transBounds.GetLeft());
    rotateMat.Set(Drawing::Matrix::TRANS_Y, bounds.GetTop() - transBounds.GetTop());
    if (!rotateMat.Invert(inverseMat)) {
        LOGE("GEPixelStretchShaderFilter::CalcInverseRotateMatrix get invert matrix failed.");
    }
    return inverseMat;
}

std::shared_ptr<Drawing::Image> GEPixelStretchShaderFilter::DrawPixelStretch(Drawing::Surface* surface,
    const std::shared_ptr<Drawing::Image>& image, const Drawing::Rect& dst, const Drawing::Rect& bounds,
    const Drawing::Rect& scaledBounds, const Vector4f& pixelStretch, Drawing::Matrix& inverseMat) const
{
    int32_t width = static_cast<int32_t>(std::ceil(dst.GetWidth()));
    int32_t height = static_cast<int32_t>(std::ceil(dst.GetHeight()));
    auto offscreenSurface = surface->MakeSurface(width, height);
    if (offscreenSurface == nullptr) {
        return nullptr;
    }
    auto offscreenCanvas = offscreenSurface->GetCanvas();
    if (offscreenCanvas == nullptr) {
        return nullptr;
    }
    offscreenCanvas->Clear(Drawing::Color::COLOR_TRANSPARENT);

    Drawing::Matrix offscreenMat = canvasInfo_.mat;
    offscreenMat.PostTranslate(-canvasInfo_.materialDst.GetLeft(), -canvasInfo_.materialDst.GetTop());
    offscreenCanvas->SetMatrix(offscreenMat);
    offscreenCanvas->Translate(bounds.GetLeft(), bounds.GetTop());

    Drawing::Brush brush;
    brush.SetBlendMode(Drawing::BlendMode::SRC);
    Drawing::TileMode pixelStretchTileMode = ToDrawingTileMode(tileMode_);
    Drawing::SamplingOptions samplingOptions;
    constexpr static float EPS = 1e-5f;
    if (pixelStretch.x_ > EPS || pixelStretch.y_ > EPS || pixelStretch.z_ > EPS || pixelStretch.w_ > EPS) {
        brush.SetShaderEffect(Drawing::ShaderEffect::CreateImageShader(
            *image, pixelStretchTileMode, pixelStretchTileMode, samplingOptions, inverseMat));
        offscreenCanvas->AttachBrush(brush);
        offscreenCanvas->DrawRect(Drawing::Rect(-pixelStretch.x_, -pixelStretch.y_,
            -pixelStretch.x_ + scaledBounds.GetWidth(), -pixelStretch.y_ + scaledBounds.GetHeight()));
        offscreenCanvas->DetachBrush();
    } else {
        inverseMat.PostScale(
            scaledBounds.GetWidth() / bounds.GetWidth(), scaledBounds.GetHeight() / bounds.GetHeight());
        brush.SetShaderEffect(Drawing::ShaderEffect::CreateImageShader(
            *image, pixelStretchTileMode, pixelStretchTileMode, samplingOptions, inverseMat));
        offscreenCanvas->Translate(-pixelStretch.x_, -pixelStretch.y_);
        offscreenCanvas->AttachBrush(brush);
        offscreenCanvas->DrawRect(Drawing::Rect(pixelStretch.x_, pixelStretch.y_,
            pixelStretch.x_ + bounds.GetWidth(), pixelStretch.y_ + bounds.GetHeight()));
        offscreenCanvas->DetachBrush();
    }
    return offscreenSurface->GetImageSnapshot();
}

} // namespace Rosen
} // namespace OHOS