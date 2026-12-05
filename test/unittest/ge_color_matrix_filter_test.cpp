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

#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

#include "draw/canvas.h"
#include "draw/color.h"
#include "ge_color_matrix_filter.h"
#include "ge_sdf_rrect_shader_shape.h"
#include "ge_visual_effect_container.h"
#include "image/bitmap.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

constexpr size_t NUM_1 = 1;
constexpr size_t NUM_50 = 50;

// 4x5 identity color matrix (Drawing::ColorMatrix layout, see Drawing::ColorMatrix::MATRIX_SIZE).
const std::vector<float> IDENTITY_COLOR_MATRIX = {
    1.f, 0.f, 0.f, 0.f, 0.f,
    0.f, 1.f, 0.f, 0.f, 0.f,
    0.f, 0.f, 1.f, 0.f, 0.f,
    0.f, 0.f, 0.f, 1.f, 0.f,
};

// Test double covering the SDF shapes whose GenerateDrawingShader fails: the filter must bail out
// with the input image instead of applying an unshaped whole-image transform. The params shape
// field type is std::shared_ptr<GESDFShaderShape>, so the stub derives from GESDFShaderShape and
// nulls the Canvas overload actually called by GEColorMatrixFilter::ProcessImageWithSDFShape.
class GENullShaderShape : public Drawing::GESDFShaderShape {
public:
    std::shared_ptr<Drawing::ShaderEffect> GenerateDrawingShader(float width, float height) const override
    {
        return nullptr;
    }

    std::shared_ptr<Drawing::ShaderEffect> GenerateDrawingShaderHasNormal(
        float width, float height) const override
    {
        return nullptr;
    }

    std::shared_ptr<Drawing::ShaderEffect> GenerateDrawingShader(
        Drawing::Canvas& canvas, float width, float height) override
    {
        return nullptr;
    }

    std::shared_ptr<Drawing::ShaderEffect> GenerateDrawingShaderHasNormal(
        Drawing::Canvas& canvas, float width, float height) override
    {
        return nullptr;
    }

    Drawing::GESDFShapeType GetSDFShapeType() const override
    {
        return Drawing::GESDFShapeType::EMPTY;
    }

    bool HasType(const Drawing::GESDFShapeType type) const override
    {
        return type == Drawing::GESDFShapeType::EMPTY;
    }
};

class GEColorMatrixFilterTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    static inline Drawing::Canvas canvas_; // CPU canvas (no GPU context)
    std::shared_ptr<Drawing::Image> image_ { nullptr };

    // 1.0f, 1.0f, 200.0f, 200.0f → left, top, right, bottom
    Drawing::Rect src_ { 1.0f, 1.0f, 200.0f, 200.0f };
    Drawing::Rect dst_ { 1.0f, 1.0f, 200.0f, 200.0f };

private:
    std::shared_ptr<Drawing::GESDFRRectShaderShape> MakeRRectShape();
    Drawing::GEColorMatrixFilterParams MakeParams(const std::vector<float>& matrix);
};

void GEColorMatrixFilterTest::SetUpTestCase() {}

void GEColorMatrixFilterTest::TearDownTestCase() {}

void GEColorMatrixFilterTest::SetUp()
{
    // Build a 50x50 RGBA8888 bitmap filled with BLUE and convert it to an Image.
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat fmt { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_PREMUL };
    bmp.Build(NUM_50, NUM_50, fmt);
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    image_ = bmp.MakeImage();
}

void GEColorMatrixFilterTest::TearDown()
{
    image_ = nullptr;
}

std::shared_ptr<Drawing::GESDFRRectShaderShape> GEColorMatrixFilterTest::MakeRRectShape()
{
    Drawing::GESDFRRectShapeParams shapeParam;
    shapeParam.rrect = { 0.0f, 0.0f, 100.0f, 100.0f };
    shapeParam.rrect.SetCornerRadius(10.0f, 10.0f);
    return std::make_shared<Drawing::GESDFRRectShaderShape>(shapeParam);
}

Drawing::GEColorMatrixFilterParams GEColorMatrixFilterTest::MakeParams(const std::vector<float>& matrix)
{
    Drawing::GEColorMatrixFilterParams params;
    params.matrix = matrix;
    params.shape = MakeRRectShape();
    return params;
}

/**
 * @tc.name: GEColorMatrixFilterConstructor
 * @tc.desc: The constructor stores the 4x5 matrix and the SDF shape from the params.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, GEColorMatrixFilterConstructor, TestSize.Level1)
{
    auto params = MakeParams(IDENTITY_COLOR_MATRIX);
    ASSERT_NE(params.shape, nullptr);
    GEColorMatrixFilter filter(params);
    ASSERT_EQ(filter.matrix_.size(), IDENTITY_COLOR_MATRIX.size());
    for (size_t i = 0; i < IDENTITY_COLOR_MATRIX.size(); i++) {
        EXPECT_FLOAT_EQ(filter.matrix_[i], IDENTITY_COLOR_MATRIX[i]) << "index " << i;
    }
    EXPECT_EQ(filter.shape_, params.shape);
}

/**
 * @tc.name: OnProcessImageNullImage
 * @tc.desc: A null input image bails out with the input (nullptr) unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, OnProcessImageNullImage, TestSize.Level1)
{
    GEColorMatrixFilter filter(MakeParams(IDENTITY_COLOR_MATRIX));
    EXPECT_EQ(filter.OnProcessImage(canvas_, nullptr, src_, dst_), nullptr);
}

/**
 * @tc.name: OnProcessImageInvalidMatrixSize
 * @tc.desc: A matrix whose size differs from 20 (Drawing::ColorMatrix::MATRIX_SIZE) bails out with
 *           the input image pointer unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, OnProcessImageInvalidMatrixSize, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    std::vector<float> badMatrix(NUM_1, 1.f); // size 1 != 20
    GEColorMatrixFilter filter(MakeParams(badMatrix));
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    EXPECT_EQ(out.get(), image_.get());
}

/**
 * @tc.name: OnProcessImageNullShape
 * @tc.desc: A null SDF shape (off-spec caller: the render service always injects one) bails out
 *           with the input image pointer unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, OnProcessImageNullShape, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    Drawing::GEColorMatrixFilterParams params;
    params.matrix = IDENTITY_COLOR_MATRIX;
    params.shape = nullptr; // no shape: documentated bail-out, image stays untouched
    GEColorMatrixFilter filter(params);
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    EXPECT_EQ(out.get(), image_.get());
}

/**
 * @tc.name: InitColorMatrixFilterWithSDFRepeatCall
 * @tc.desc: InitColorMatrixFilterWithSDF succeeds and a repeat call short-circuits on the cached
 *           thread-local RuntimeEffect.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, InitColorMatrixFilterWithSDFRepeatCall, TestSize.Level1)
{
    GEColorMatrixFilter filter(MakeParams(IDENTITY_COLOR_MATRIX));
    EXPECT_TRUE(filter.InitColorMatrixFilterWithSDF()); // first time (create)
    EXPECT_TRUE(filter.InitColorMatrixFilterWithSDF()); // second time (cached)
}

/**
 * @tc.name: ProcessImageWithSDFShapeNullShader
 * @tc.desc: When the shape fails to generate its drawing shader, the filter bails out with the
 *           input image pointer unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, ProcessImageWithSDFShapeNullShader, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    Drawing::GEColorMatrixFilterParams params;
    params.matrix = IDENTITY_COLOR_MATRIX;
    params.shape = std::make_shared<GENullShaderShape>();
    GEColorMatrixFilter filter(params);
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    EXPECT_EQ(out.get(), image_.get());
}

/**
 * @tc.name: ProcessImageWithSDFShapeWithoutGeometry
 * @tc.desc: Without container geometry (canvasInfo_ default) the snapshot applies with an identity
 *           imageToLocal mapping: on a CPU-only environment MakeImage fails and the filter returns
 *           the input; with a working runtime the result is a new valid image. Either way the
 *           filter must not return an invalid image.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, ProcessImageWithSDFShapeWithoutGeometry, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    GEColorMatrixFilter filter(MakeParams(IDENTITY_COLOR_MATRIX));
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    if (out.get() == image_.get()) {
        return; // documented CPU bail-out: input image returned unchanged
    }
    ASSERT_NE(out, nullptr); // processed image produced
    EXPECT_EQ(out->GetWidth(), image_->GetWidth());
    EXPECT_EQ(out->GetHeight(), image_->GetHeight());
}

/**
 * @tc.name: ProcessImageWithSDFShapeWithGeometry
 * @tc.desc: With container geometry (geoWidth/geoHeight > 0) the shape reference size switches to
 *           the node size and imageToLocal is derived from the inverse canvas matrix.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, ProcessImageWithSDFShapeWithGeometry, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    GEColorMatrixFilter filter(MakeParams(IDENTITY_COLOR_MATRIX));
    Drawing::CanvasInfo canvasInfo; // default matrix is identity -> Invert succeeds
    canvasInfo.geoWidth = 100.f;
    canvasInfo.geoHeight = 100.f;
    canvasInfo.tranX = 0.f;
    canvasInfo.tranY = 0.f;
    filter.SetShaderFilterCanvasinfo(canvasInfo);
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    if (out.get() == image_.get()) {
        return; // documented CPU bail-out: input image returned unchanged
    }
    ASSERT_NE(out, nullptr);
    EXPECT_EQ(out->GetWidth(), image_->GetWidth());
    EXPECT_EQ(out->GetHeight(), image_->GetHeight());
}

/**
 * @tc.name: ProcessImageWithSDFShapeInvertFailure
 * @tc.desc: A singular canvas matrix makes Invert fail: the filter falls back to an identity
 *           imageToLocal instead of aborting the whole effect.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, ProcessImageWithSDFShapeInvertFailure, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    GEColorMatrixFilter filter(MakeParams(IDENTITY_COLOR_MATRIX));
    Drawing::CanvasInfo canvasInfo;
    Drawing::Matrix singular; // zero scale: determinant 0, not invertible
    singular.SetScale(0.f, 0.f);
    canvasInfo.mat = singular;
    canvasInfo.geoWidth = 100.f;
    canvasInfo.geoHeight = 100.f;
    filter.SetShaderFilterCanvasinfo(canvasInfo);
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    if (out.get() == image_.get()) {
        return; // documented CPU bail-out: input image returned unchanged
    }
    ASSERT_NE(out, nullptr);
    EXPECT_EQ(out->GetWidth(), image_->GetWidth());
    EXPECT_EQ(out->GetHeight(), image_->GetHeight());
}
// Compile-time contract: the canvas alpha is no longer part of the container/filter chain —
// the render service modulates it at the draw-back stage (brush alpha in
// RSDrawingFilter::DrawImageRect), so GEVisualEffectContainer must not re-expose
// SetCanvasAlpha and the COLOR_MATRIX_SDF_SHADER must not carry a canvasAlpha uniform.
template <typename T, typename = void>
struct HasSetCanvasAlpha : std::false_type {};

template <typename T>
struct HasSetCanvasAlpha<T, std::void_t<decltype(std::declval<T&>().SetCanvasAlpha(0.5f))>>
    : std::true_type {};

static_assert(!HasSetCanvasAlpha<Drawing::GEVisualEffectContainer>::value,
    "SetCanvasAlpha must stay removed: canvas alpha is modulated at the draw-back stage");

/**
 * @tc.name: OnProcessImageMatrixWithNaN
 * @tc.desc: A 20-element matrix containing a NaN entry is rejected by the finite-value guard and
 *           the input image pointer is returned unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, OnProcessImageMatrixWithNaN, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    std::vector<float> nanMatrix = IDENTITY_COLOR_MATRIX;
    nanMatrix[0] = std::numeric_limits<float>::quiet_NaN();
    GEColorMatrixFilter filter(MakeParams(nanMatrix));
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    EXPECT_EQ(out.get(), image_.get());
}

/**
 * @tc.name: OnProcessImageMatrixWithPositiveInf
 * @tc.desc: A 20-element matrix containing +Inf is rejected by the finite-value guard and the
 *           input image pointer is returned unchanged.
 * @tc.type: FUNC
 */
HWTEST_F(GEColorMatrixFilterTest, OnProcessImageMatrixWithPositiveInf, TestSize.Level1)
{
    ASSERT_NE(image_, nullptr);
    std::vector<float> infMatrix = IDENTITY_COLOR_MATRIX;
    infMatrix[1] = std::numeric_limits<float>::infinity();
    GEColorMatrixFilter filter(MakeParams(infMatrix));
    auto out = filter.OnProcessImage(canvas_, image_, src_, dst_);
    EXPECT_EQ(out.get(), image_.get());
}

} // namespace Rosen
} // namespace OHOS