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
#include "ge_color_matrix_filter.h"

#include <cmath>

#include "ge_common.h"
#include "ge_log.h"
#include "ge_shader_diagnostics.h"
#include "utils/matrix.h"

namespace OHOS {
namespace Rosen {
namespace {
constexpr size_t COLOR_MATRIX_SIZE = 20;

constexpr const char* COLOR_MATRIX_SDF_SHADER = R"(
    uniform float colorMatrix[20];
    uniform shader imageShader;
    uniform shader sdfShape;
    uniform float3x3 imageToLocal;

    half4 main(float2 coord)
    {
        vec4 c = imageShader.eval(coord); // premultiplied
        if (c.a > 0.0) {
            c.rgb /= c.a;
        } else {
            c.rgb = vec3(0.0);
        }
        vec4 result = vec4(
            colorMatrix[0] * c.r + colorMatrix[1] * c.g + colorMatrix[2] * c.b + colorMatrix[3] * c.a
                + colorMatrix[4],
            colorMatrix[5] * c.r + colorMatrix[6] * c.g + colorMatrix[7] * c.b + colorMatrix[8] * c.a
                + colorMatrix[9],
            colorMatrix[10] * c.r + colorMatrix[11] * c.g + colorMatrix[12] * c.b + colorMatrix[13] * c.a
                + colorMatrix[14],
            colorMatrix[15] * c.r + colorMatrix[16] * c.g + colorMatrix[17] * c.b + colorMatrix[18] * c.a
                + colorMatrix[19]);
        result.a = clamp(result.a, 0.0, 1.0);
        result.rgb *= result.a;
        float2 local = (imageToLocal * float3(coord.x, coord.y, 1.0)).xy;
        float d = sdfShape.eval(local).a;
        result *= 1.0 - smoothstep(-1.0, 0.0, d);
        return half4(result);
    }
)";
} // namespace

GEColorMatrixFilter::GEColorMatrixFilter(const Drawing::GEColorMatrixFilterParams& params)
{
    matrix_ = params.matrix;
    shape_ = params.shape;
}

thread_local static std::shared_ptr<Drawing::RuntimeEffect> g_colorMatrixFilterSDFEffect;

std::shared_ptr<Drawing::Image> GEColorMatrixFilter::OnProcessImage(Drawing::Canvas& canvas,
    const std::shared_ptr<Drawing::Image> image, const Drawing::Rect& src, const Drawing::Rect& dst)
{
    if (!image) {
        LOGE("GEColorMatrixFilter::OnProcessImage input image is null");
        return image;
    }
    if (matrix_.size() != COLOR_MATRIX_SIZE) {
        LOGE("GEColorMatrixFilter::OnProcessImage invalid matrix size %{public}zu", matrix_.size());
        return image;
    }
    for (float item : matrix_) {
        if (!std::isfinite(item)) {
            LOGE("GEColorMatrixFilter::OnProcessImage matrix contains NaN or Inf");
            return image;
        }
    }
    if (shape_ == nullptr) {
        LOGE("GEColorMatrixFilter::OnProcessImage SDF shape is null");
        return image;
    }
    return ProcessImageWithSDFShape(canvas, image);
}

std::shared_ptr<Drawing::Image> GEColorMatrixFilter::ProcessImageWithSDFShape(Drawing::Canvas& canvas,
    const std::shared_ptr<Drawing::Image> image)
{
    if (!InitColorMatrixFilterWithSDF()) {
        return image;
    }
    float imageWidth = static_cast<float>(image->GetWidth());
    float imageHeight = static_cast<float>(image->GetHeight());
    const bool hasGeometry = canvasInfo_.geoWidth > 0.0f && canvasInfo_.geoHeight > 0.0f;
    float shapeWidth = hasGeometry ? canvasInfo_.geoWidth : imageWidth;
    float shapeHeight = hasGeometry ? canvasInfo_.geoHeight : imageHeight;
    Drawing::Matrix imageToLocal;
    if (hasGeometry && canvasInfo_.mat.Invert(imageToLocal)) {
        const float offsetX = imageToLocal.Get(Drawing::Matrix::SCALE_X) * canvasInfo_.tranX +
            imageToLocal.Get(Drawing::Matrix::SKEW_X) * canvasInfo_.tranY +
            imageToLocal.Get(Drawing::Matrix::TRANS_X);
        const float offsetY = imageToLocal.Get(Drawing::Matrix::SKEW_Y) * canvasInfo_.tranX +
            imageToLocal.Get(Drawing::Matrix::SCALE_Y) * canvasInfo_.tranY +
            imageToLocal.Get(Drawing::Matrix::TRANS_Y);
        imageToLocal.Set(Drawing::Matrix::TRANS_X, offsetX);
        imageToLocal.Set(Drawing::Matrix::TRANS_Y, offsetY);
    } else {
        imageToLocal = Drawing::Matrix();
    }
    auto sdfShader = shape_->GenerateDrawingShader(canvas, shapeWidth, shapeHeight);
    if (sdfShader == nullptr) {
        LOGE("GEColorMatrixFilter::ProcessImageWithSDFShape failed to generate SDF shader");
        return image;
    }
    Drawing::RuntimeShaderBuilder builder(g_colorMatrixFilterSDFEffect);
    Drawing::Matrix matrix;
    auto imageShader = Drawing::ShaderEffect::CreateImageShader(*image, Drawing::TileMode::CLAMP,
        Drawing::TileMode::CLAMP, Drawing::SamplingOptions(Drawing::FilterMode::LINEAR), matrix);
    builder.SetChild("imageShader", imageShader);
    builder.SetChild("sdfShape", sdfShader);
    builder.SetUniform("imageToLocal", imageToLocal);
    builder.SetUniform("colorMatrix", matrix_.data(), matrix_.size());
#ifdef RS_ENABLE_GPU
    auto outImage = builder.MakeImage(canvas.GetGPUContext().get(), nullptr, image->GetImageInfo(), false);
#else
    auto outImage = builder.MakeImage(nullptr, nullptr, image->GetImageInfo(), false);
#endif
    if (outImage == nullptr) {
        LOGE("GEColorMatrixFilter::ProcessImageWithSDFShape MakeImage failed");
        return image;
    }
    return outImage;
}

bool GEColorMatrixFilter::InitColorMatrixFilterWithSDF()
{
    if (g_colorMatrixFilterSDFEffect != nullptr) {
        return true;
    }
    g_colorMatrixFilterSDFEffect = GECreateRuntimeEffectForShader(COLOR_MATRIX_SDF_SHADER);
    if (g_colorMatrixFilterSDFEffect == nullptr) {
        LOGE("GEColorMatrixFilter::InitColorMatrixFilterWithSDF effect create failed");
        return false;
    }
    return true;
}

} // namespace Rosen
} // namespace OHOS