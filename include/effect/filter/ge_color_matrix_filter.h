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
#ifndef GRAPHICS_EFFECT_GE_COLOR_MATRIX_FILTER_H
#define GRAPHICS_EFFECT_GE_COLOR_MATRIX_FILTER_H

#include "ge_filter_type_info.h"
#include "ge_shader_filter.h"
#include "ge_visual_effect.h"

#include "effect/runtime_effect.h"
#include "effect/runtime_shader_builder.h"

namespace OHOS {
namespace Rosen {

class GEColorMatrixFilter : public GEShaderFilter {
public:
    GE_EXPORT GEColorMatrixFilter(const Drawing::GEColorMatrixFilterParams& params);
    ~GEColorMatrixFilter() override = default;
    DECLARE_GEFILTER_TYPEFUNC(GEColorMatrixFilter, Drawing::GEColorMatrixFilterParams);

    GE_EXPORT std::shared_ptr<Drawing::Image> OnProcessImage(Drawing::Canvas &canvas,
        const std::shared_ptr<Drawing::Image> image, const Drawing::Rect &src, const Drawing::Rect &dst) override;

private:
    bool InitColorMatrixFilterWithSDF();
    std::shared_ptr<Drawing::Image> ProcessImageWithSDFShape(Drawing::Canvas& canvas,
        const std::shared_ptr<Drawing::Image> image);
    std::vector<float> matrix_;
    std::shared_ptr<Drawing::GEShaderShape> shape_ = nullptr;
};
} // namespace Rosen
} // namespace OHOS

#endif // GRAPHICS_EFFECT_GE_COLOR_MATRIX_FILTER_H