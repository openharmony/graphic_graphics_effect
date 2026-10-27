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

#include "ge_pixel_stretch_shader_filter.h"

#include "draw/color.h"
#include "draw/surface.h"
#include "image/bitmap.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
class PixelStretchTestCanvas final : public Drawing::Canvas {
public:
    explicit PixelStretchTestCanvas(Drawing::Surface* surface) : surface_(surface) {}

    Drawing::Surface* GetSurface() const override
    {
        return surface_;
    }

private:
    Drawing::Surface* surface_ = nullptr;
};

std::shared_ptr<Drawing::Surface> MakeRasterSurface(int width, int height)
{
    auto surface = std::make_shared<Drawing::Surface>();
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bmp.Build(width, height, format);
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    surface->Bind(bmp);
    return surface;
}
} // namespace

class GEPixelStretchShaderFilterTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static inline Drawing::Canvas noSurfaceCanvas_;
    std::shared_ptr<Drawing::Image> image_ { nullptr };
    Drawing::Rect src_ { 0.0f, 0.0f, 50.0f, 50.0f };
    Drawing::Rect dst_ { -10.0f, -10.0f, 70.0f, 70.0f };

    const int imageWidth_ = 50;
    const int imageHeight_ = 50;
};

void GEPixelStretchShaderFilterTest::SetUpTestCase() {}
void GEPixelStretchShaderFilterTest::TearDownTestCase() {}

void GEPixelStretchShaderFilterTest::SetUp()
{
    noSurfaceCanvas_.Restore();

    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bmp.Build(imageWidth_, imageHeight_, format);
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    image_ = bmp.MakeImage();
}

void GEPixelStretchShaderFilterTest::TearDown() {}

/**
 * @tc.name: ConstructWithFiniteParams
 * @tc.desc: Finite constructor parameters are accepted.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithFiniteParams, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 1.0f;
    params.top = 2.0f;
    params.right = 3.0f;
    params.bottom = 4.0f;
    params.tileMode = 1;
    params.isPercent = false;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_NE(filter, nullptr);
}

/**
 * @tc.name: ConstructWithInfiniteLeft
 * @tc.desc: An infinite left stretch clears all stretch values.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfiniteLeft, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = std::numeric_limits<float>::infinity();
    params.top = 1.0f;
    params.right = 1.0f;
    params.bottom = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ConstructWithInfiniteTop
 * @tc.desc: An infinite top stretch clears all stretch values.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfiniteTop, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.top = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ConstructWithInfiniteRight
 * @tc.desc: An infinite right stretch clears all stretch values.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfiniteRight, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ConstructWithInfiniteBottom
 * @tc.desc: An infinite bottom stretch clears all stretch values.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfiniteBottom, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ValidateInputWithNullImage
 * @tc.desc: A null input image is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputWithNullImage, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, nullptr, src_, dst_), nullptr);
}

/**
 * @tc.name: ValidateInputWithZeroWidth
 * @tc.desc: An image with zero width is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputWithZeroWidth, TestSize.Level1)
{
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bmp.Build(0, 10, format); // 0: zero width
    auto emptyImage = bmp.MakeImage();
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, emptyImage, src_, dst_), nullptr);
}

/**
 * @tc.name: ValidateInputWithZeroHeight
 * @tc.desc: An image with zero height is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputWithZeroHeight, TestSize.Level1)
{
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bmp.Build(10, 0, format); // 0: zero height
    auto emptyImage = bmp.MakeImage();
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, emptyImage, src_, dst_), nullptr);
}

/**
 * @tc.name: AllZeroStretchReturnsOriginal
 * @tc.desc: All-zero stretch returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, AllZeroStretchReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: MixedSignStretchReturnsOriginal
 * @tc.desc: Mixed-sign stretch returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, MixedSignStretchReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    params.bottom = -5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: NullSurfaceReturnsOriginal
 * @tc.desc: A canvas without surface returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NullSurfaceReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: InvalidDstWidthReturnsOriginal
 * @tc.desc: A zero-width destination returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidDstWidthReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidDst { 0.0f, 0.0f, 0.0f, 50.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, invalidDst), image_);
}

/**
 * @tc.name: InvalidDstHeightReturnsOriginal
 * @tc.desc: A negative-height destination returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidDstHeightReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidDst { 0.0f, 0.0f, 50.0f, -1.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, invalidDst), image_);
}

/**
 * @tc.name: InvalidSrcWidthReturnsOriginal
 * @tc.desc: A zero-width source returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidSrcWidthReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidSrc { 0.0f, 0.0f, 0.0f, 50.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, invalidSrc, dst_), image_);
}

/**
 * @tc.name: InvalidSrcHeightReturnsOriginal
 * @tc.desc: A zero-height source returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidSrcHeightReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidSrc { 0.0f, 0.0f, 50.0f, 0.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, invalidSrc, dst_), image_);
}

/**
 * @tc.name: TileModeMapping
 * @tc.desc: All supported tile modes and an illegal value map without crashing.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, TileModeMapping, TestSize.Level1)
{
    for (int mode = 0; mode <= 4; mode++) {
        Drawing::GEPixelStretchShaderFilterParams params;
        params.left = 4.0f;
        params.top = 4.0f;
        params.right = 4.0f;
        params.bottom = 4.0f;
        params.tileMode = mode;
        auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
        auto surface = MakeRasterSurface(80, 80);
        PixelStretchTestCanvas canvas(surface.get());
        auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
        EXPECT_NE(result, nullptr);
        EXPECT_EQ(result->GetWidth(), 80);
    }
}

/**
 * @tc.name: PercentStretchPositive
 * @tc.desc: Percent stretch values are scaled by the source size.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PercentStretchPositive, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 0.2f;
    params.top = 0.1f;
    params.right = 0.2f;
    params.bottom = 0.1f;
    params.isPercent = true;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: AbsoluteStretchPositive
 * @tc.desc: Absolute stretch values are used as pixels.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, AbsoluteStretchPositive, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 8.0f;
    params.top = 6.0f;
    params.right = 8.0f;
    params.bottom = 6.0f;
    params.isPercent = false;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: ImageSmallerThanDstStillStretches
 * @tc.desc: An image smaller than dst still goes through the stretch path.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ImageSmallerThanDstStillStretches, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 10.0f;
    params.top = 10.0f;
    params.right = 10.0f;
    params.bottom = 10.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_NE(result, image_);
}

/**
 * @tc.name: StretchOutOutputSize
 * @tc.desc: Positive stretch output has the destination size.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchOutOutputSize, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 3.0f;
    params.top = 5.0f;
    params.right = 7.0f;
    params.bottom = 9.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
    EXPECT_EQ(result->GetHeight(), 80);
}

/**
 * @tc.name: StretchInOutputSize
 * @tc.desc: Negative stretch output has the source size.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInOutputSize, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -3.0f;
    params.top = -5.0f;
    params.right = -7.0f;
    params.bottom = -9.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 50);
    EXPECT_EQ(result->GetHeight(), 50);
}

/**
 * @tc.name: StretchInScaledWidthInvalid
 * @tc.desc: Negative stretch that makes scaled width non-positive returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInScaledWidthInvalid, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -30.0f;
    params.right = -30.0f;
    params.top = -1.0f;
    params.bottom = -1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInScaledHeightInvalid
 * @tc.desc: Negative stretch that makes scaled height non-positive returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInScaledHeightInvalid, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -1.0f;
    params.right = -1.0f;
    params.top = -30.0f;
    params.bottom = -30.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInPercent
 * @tc.desc: Negative percent stretch shrinks the image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInPercent, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -0.1f;
    params.top = -0.1f;
    params.right = -0.1f;
    params.bottom = -0.1f;
    params.isPercent = true;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 50);
}

/**
 * @tc.name: TileModeRepeatStretchOut
 * @tc.desc: Positive stretch with REPEAT tile mode keeps the destination size.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, TileModeRepeatStretchOut, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 10.0f;
    params.top = 10.0f;
    params.right = 10.0f;
    params.bottom = 10.0f;
    params.tileMode = 1;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: OffscreenCreateFailureReturnsOriginal
 * @tc.desc: Offscreen allocation failure returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, OffscreenCreateFailureReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 100000.0f;
    params.top = 100000.0f;
    params.right = 100000.0f;
    params.bottom = 100000.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect hugeDst { -100000.0f, -100000.0f, 400000.0f, 400000.0f };
    auto result = filter->OnProcessImage(canvas, image_, src_, hugeDst);
    EXPECT_TRUE(result == image_ || result == nullptr);
}

/**
 * @tc.name: ValidateInputWithEmptyImage
 * @tc.desc: A non-null image with zero width is rejected.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputWithEmptyImage, TestSize.Level1)
{
    auto emptyImage = std::make_shared<Drawing::Image>();
    ASSERT_NE(emptyImage, nullptr);
    EXPECT_EQ(emptyImage->GetWidth(), 0);
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, emptyImage, src_, dst_), nullptr);
}

/**
 * @tc.name: GetStretchTypeTopOnly
 * @tc.desc: Only the top stretch is non-zero, exercising the second equality check.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, GetStretchTypeTopOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.top = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: GetStretchTypeRightOnly
 * @tc.desc: Only the right stretch is non-zero, exercising the third equality check.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, GetStretchTypeRightOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: GetStretchTypeBottomOnly
 * @tc.desc: Only the bottom stretch is non-zero, exercising the fourth equality check.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, GetStretchTypeBottomOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInOffscreenCreateFailureReturnsOriginal
 * @tc.desc: Negative stretch whose offscreen surface cannot be created returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInOffscreenCreateFailureReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -1.0f;
    params.top = -1.0f;
    params.right = -1.0f;
    params.bottom = -1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect hugeSrc { 0.0f, 0.0f, 400000.0f, 400000.0f };
    auto result = filter->OnProcessImage(canvas, image_, hugeSrc, dst_);
    EXPECT_TRUE(result == image_ || result == nullptr);
}

} // namespace Rosen
} // namespace OHOS
