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

#include <cstdint>
#include <limits>
#include <gtest/gtest.h>
#include <vector>

#include "ge_pixel_stretch_shader_filter.h"

#include "draw/brush.h"
#include "draw/color.h"
#include "draw/surface.h"
#include "ge_effect_factory.h"
#include "ge_visual_effect.h"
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
    Drawing::ImageInfo info(width, height, Drawing::ColorType::COLORTYPE_RGBA_8888,
        Drawing::AlphaType::ALPHATYPE_PREMUL);
    auto surface = Drawing::Surface::MakeRaster(info);
    if (surface != nullptr && surface->GetCanvas() != nullptr) {
        surface->GetCanvas()->Clear(Drawing::Color::COLOR_BLUE);
    }
    return surface;
}

std::shared_ptr<Drawing::Image> MakeColumnStrip(const std::vector<uint32_t>& colors, int32_t height)
{
    const int32_t width = static_cast<int32_t>(colors.size());
    auto surface = MakeRasterSurface(width, height);
    auto canvas = surface->GetCanvas();
    if (canvas == nullptr) {
        return nullptr;
    }
    Drawing::Brush brush;
    for (int32_t column = 0; column < width; column++) {
        brush.SetColor(colors[column]);
        canvas->AttachBrush(brush);
        canvas->DrawRect(Drawing::Rect(column, 0, column + 1, height));
        canvas->DetachBrush();
    }
    return surface->GetImageSnapshot();
}

std::shared_ptr<Drawing::Image> MakeRowStrip(const std::vector<uint32_t>& colors, int32_t width)
{
    const int32_t height = static_cast<int32_t>(colors.size());
    auto surface = MakeRasterSurface(width, height);
    auto canvas = surface->GetCanvas();
    if (canvas == nullptr) {
        return nullptr;
    }
    Drawing::Brush brush;
    for (int32_t row = 0; row < height; row++) {
        brush.SetColor(colors[row]);
        canvas->AttachBrush(brush);
        canvas->DrawRect(Drawing::Rect(0, row, width, row + 1));
        canvas->DetachBrush();
    }
    return surface->GetImageSnapshot();
}

std::vector<uint32_t> ReadImagePixels(const std::shared_ptr<Drawing::Image>& image)
{
    const int32_t width = image->GetWidth();
    const int32_t height = image->GetHeight();
    std::vector<uint32_t> pixels(static_cast<size_t>(width) * height, 0);
    Drawing::ImageInfo info(width, height, Drawing::ColorType::COLORTYPE_RGBA_8888,
        Drawing::AlphaType::ALPHATYPE_PREMUL);
    if (!image->ReadPixels(info, pixels.data(), width * sizeof(uint32_t), 0, 0)) {
        return {};
    }
    return pixels;
}
} // namespace

class GEPixelStretchShaderFilterTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    Drawing::Canvas noSurfaceCanvas_;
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
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bmp.Build(imageWidth_, imageHeight_, format);
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    image_ = bmp.MakeImage();
}

void GEPixelStretchShaderFilterTest::TearDown() {}

/**
 * @tc.name: NamedPercentEffectForwardsParameters
 * @tc.desc: The named percent effect forwards all bands and tile mode to the shared filter.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NamedPercentEffectForwardsParameters, TestSize.Level1)
{
    Drawing::GEVisualEffect effect("PixelStretchPercent");
    effect.SetParam("PixelStretchPercent_Left", 0.1f);
    effect.SetParam("PixelStretchPercent_Top", 0.2f);
    effect.SetParam("PixelStretchPercent_Right", 0.3f);
    effect.SetParam("PixelStretchPercent_Bottom", 0.4f);
    constexpr auto tileMode = static_cast<int32_t>(Drawing::TileMode::MIRROR);
    effect.SetParam("PixelStretchPercent_TileMode", tileMode);

    auto filter = GraphicsEffectEngine::GEEffectFactory::CreateFilter(effect.GetImpl());
    ASSERT_NE(filter, nullptr);
    ASSERT_EQ(filter->Type(), Drawing::GEFilterType::PIXEL_STRETCH);
    auto stretch = std::static_pointer_cast<GEPixelStretchShaderFilter>(filter);
    EXPECT_FLOAT_EQ(stretch->left_, 0.1f);
    EXPECT_FLOAT_EQ(stretch->top_, 0.2f);
    EXPECT_FLOAT_EQ(stretch->right_, 0.3f);
    EXPECT_FLOAT_EQ(stretch->bottom_, 0.4f);
    EXPECT_EQ(stretch->tileMode_, tileMode);
    EXPECT_TRUE(stretch->isPercent_);
}

/**
 * @tc.name: NamedPixelEffectForwardsParameters
 * @tc.desc: The named PixelStretch effect forwards all pixel and bool parameters through reflection.
 * @tc.type: FUNC
 * @tc.require: issue26800
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NamedPixelEffectForwardsParameters, TestSize.Level1)
{
    Drawing::GEVisualEffect effect("PixelStretch");
    effect.SetParam("PixelStretch_Left", 1.0f);
    effect.SetParam("PixelStretch_Top", 2.0f);
    effect.SetParam("PixelStretch_Right", 3.0f);
    effect.SetParam("PixelStretch_Bottom", 4.0f);
    constexpr auto tileMode = static_cast<int32_t>(Drawing::TileMode::REPEAT);
    effect.SetParam("PixelStretch_TileMode", tileMode);
    effect.SetParam("PixelStretch_IsPercent", true);

    auto filter = GraphicsEffectEngine::GEEffectFactory::CreateFilter(effect.GetImpl());
    ASSERT_NE(filter, nullptr);
    ASSERT_EQ(filter->Type(), Drawing::GEFilterType::PIXEL_STRETCH);
    auto stretch = std::static_pointer_cast<GEPixelStretchShaderFilter>(filter);
    EXPECT_FLOAT_EQ(stretch->left_, 1.0f);
    EXPECT_FLOAT_EQ(stretch->top_, 2.0f);
    EXPECT_FLOAT_EQ(stretch->right_, 3.0f);
    EXPECT_FLOAT_EQ(stretch->bottom_, 4.0f);
    EXPECT_EQ(stretch->tileMode_, tileMode);
    EXPECT_TRUE(stretch->isPercent_);

    Drawing::GEVisualEffect pixelEffect("PixelStretch");
    pixelEffect.SetParam("PixelStretch_Left", 2.0f);
    pixelEffect.SetParam("PixelStretch_Right", -3.0f);
    pixelEffect.SetParam("PixelStretch_IsPercent", false);

    auto pixelFilter = GraphicsEffectEngine::GEEffectFactory::CreateFilter(pixelEffect.GetImpl());
    ASSERT_NE(pixelFilter, nullptr);
    ASSERT_EQ(pixelFilter->Type(), Drawing::GEFilterType::PIXEL_STRETCH);
    auto pixelStretch = std::static_pointer_cast<GEPixelStretchShaderFilter>(pixelFilter);
    EXPECT_FLOAT_EQ(pixelStretch->left_, 2.0f);
    EXPECT_FLOAT_EQ(pixelStretch->right_, -3.0f);
    EXPECT_FALSE(pixelStretch->isPercent_);
}

/**
 * @tc.name: NamedPercentEffectDrawsWithNodeWidth
 * @tc.desc: The named percent effect shrinks the image by a fraction of the node width.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NamedPercentEffectDrawsWithNodeWidth, TestSize.Level1)
{
    const std::vector<uint32_t> colors { Drawing::Color::COLOR_RED, Drawing::Color::COLOR_RED,
        Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_GREEN };
    constexpr int32_t width = 4;
    constexpr int32_t height = 3;
    auto image = MakeColumnStrip(colors, height);
    ASSERT_NE(image, nullptr);

    Drawing::GEVisualEffect effect("PixelStretchPercent");
    effect.SetParam("PixelStretchPercent_Right", -0.5f);
    auto filter = GraphicsEffectEngine::GEEffectFactory::CreateFilter(effect.GetImpl());
    ASSERT_NE(filter, nullptr);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect bounds { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, bounds, bounds);
    ASSERT_NE(result, nullptr);
    auto pixels = ReadImagePixels(result);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(width) * height);
    ASSERT_EQ(sourcePixels.size(), pixels.size());
    EXPECT_EQ(pixels[0], sourcePixels[0]);
    EXPECT_EQ(pixels[1], sourcePixels[2]);
}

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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(static_cast<int32_t>(dst_.GetWidth()), static_cast<int32_t>(dst_.GetHeight()));
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(static_cast<int32_t>(dst_.GetWidth()), static_cast<int32_t>(dst_.GetHeight()));
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidDst { 0.0f, 0.0f, 50.0f, -1.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, invalidDst), image_);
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
        Drawing::CanvasInfo info;
        info.geoWidth = imageWidth_;
        info.geoHeight = imageHeight_;
        filter->SetShaderFilterCanvasinfo(info);
        auto surface = MakeRasterSurface(80, 80);
        PixelStretchTestCanvas canvas(surface.get());
        auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
        EXPECT_NE(result, nullptr);
        EXPECT_EQ(result->GetWidth(), 80);
    }
}

/**
 * @tc.name: PercentStretchPositive
 * @tc.desc: Percent stretch values are scaled by the node size.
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    info.tranX = dst_.GetLeft();
    info.tranY = dst_.GetTop();
    info.materialDst = Drawing::RectF(dst_.GetLeft(), dst_.GetTop(), dst_.GetRight(), dst_.GetBottom());
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: PercentStretchUsesNodeWidth
 * @tc.desc: A clipped snapshot still resolves the percent stretch against the node width, not the visible width.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PercentStretchUsesNodeWidth, TestSize.Level1)
{
    constexpr int32_t width = 10;
    constexpr int32_t height = 3;
    constexpr float percent = -0.3f;
    constexpr float nodeWidth = 20.0f;
    constexpr int32_t paintedWidth = 4; // 10 visible pixels minus a six-pixel band.
    auto image = MakeColumnStrip(
        { Drawing::Color::COLOR_RED, Drawing::Color::COLOR_RED, Drawing::Color::COLOR_RED, Drawing::Color::COLOR_RED,
            Drawing::Color::COLOR_RED, Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_GREEN,
            Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_GREEN },
        height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = percent;
    params.isPercent = true;
    params.tileMode = static_cast<int32_t>(Drawing::TileMode::DECAL);
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = nodeWidth;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);

    auto sourcePixels = ReadImagePixels(image);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    ASSERT_EQ(resultPixels.size(), sourcePixels.size());
    EXPECT_EQ(resultPixels[0], sourcePixels[0]);
    EXPECT_EQ(resultPixels[paintedWidth - 1], sourcePixels[width - 1]);
    EXPECT_EQ(resultPixels[paintedWidth], 0u);
    EXPECT_EQ(resultPixels[width - 1], 0u);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, src_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 50);
    EXPECT_EQ(result->GetHeight(), 50);
}

/**
 * @tc.name: StretchInScaledWidthInvalid
 * @tc.desc: Non-positive scaled width returns the original image.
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInScaledHeightInvalid
 * @tc.desc: Non-positive scaled height returns the original image.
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, src_);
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: OffscreenCreateFailureReturnsOriginal
 * @tc.desc: Offscreen allocation failure returns nullptr so callers can skip drawing.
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    constexpr float hugeSpan = 1000000000.0f;
    Drawing::Rect hugeDst { -100000.0f, -100000.0f, hugeSpan, hugeSpan };
    auto result = filter->OnProcessImage(canvas, image_, src_, hugeDst);
    EXPECT_EQ(result, nullptr);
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
 * @tc.name: ResolvePixelStretchTopOnly
 * @tc.desc: Only the top stretch is non-zero, exercising the top near-zero check in ResolvePixelStretch.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ResolvePixelStretchTopOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.top = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ResolvePixelStretchRightOnly
 * @tc.desc: Only the right stretch is non-zero, exercising the right near-zero check in ResolvePixelStretch.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ResolvePixelStretchRightOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: ResolvePixelStretchBottomOnly
 * @tc.desc: Only the bottom stretch is non-zero, exercising the bottom near-zero check in ResolvePixelStretch.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ResolvePixelStretchBottomOnly, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInOffscreenCreateFailureReturnsOriginal
 * @tc.desc: Negative stretch whose offscreen surface cannot be created returns nullptr.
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
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    constexpr float hugeSpan = 1000000000.0f;
    Drawing::Rect hugeDst { 0.0f, 0.0f, hugeSpan, hugeSpan };
    auto result = filter->OnProcessImage(canvas, image_, src_, hugeDst);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: PositiveStretchRepeatsTrailingEdge
 * @tc.desc: The stretched band repeats the trailing column of the snapshot and the whole draw rect is painted.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PositiveStretchRepeatsTrailingEdge, TestSize.Level1)
{
    constexpr int32_t width = 4;
    constexpr int32_t height = 4;
    constexpr int32_t stretch = 2;
    auto image = MakeColumnStrip({ Drawing::Color::COLOR_RED, Drawing::Color::COLOR_GREEN,
        Drawing::Color::COLOR_WHITE, Drawing::Color::COLOR_BLACK }, height);
    ASSERT_NE(image, nullptr);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = stretch;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(width + stretch, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    Drawing::Rect dst { 0.0f, 0.0f, width + stretch, height };
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), width + stretch);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(resultPixels.size(), static_cast<size_t>(width + stretch) * height);

    // The snapshot handed to the filter is already one pixel smaller, so the band repeats its trailing column and the
    // whole draw rect is painted.
    EXPECT_EQ(resultPixels[width + stretch - 1], sourcePixels[width - 1]);
    EXPECT_EQ(resultPixels[width + stretch - 2], sourcePixels[width - 1]);
}

/**
 * @tc.name: PositiveStretchRepeatsTrailingRow
 * @tc.desc: A bottom stretch repeats the trailing row of the snapshot and the whole draw rect is painted.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PositiveStretchRepeatsTrailingRow, TestSize.Level1)
{
    constexpr int32_t width = 4;
    constexpr int32_t height = 4;
    constexpr int32_t stretch = 2;
    auto image = MakeRowStrip({ Drawing::Color::COLOR_RED, Drawing::Color::COLOR_GREEN,
        Drawing::Color::COLOR_WHITE, Drawing::Color::COLOR_BLACK }, width);
    ASSERT_NE(image, nullptr);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = stretch;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(width, height + stretch);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    Drawing::Rect dst { 0.0f, 0.0f, width, height + stretch };
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetHeight(), height + stretch);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(resultPixels.size(), static_cast<size_t>(width) * (height + stretch));

    constexpr int32_t sampleColumn = 1;
    EXPECT_EQ(resultPixels[static_cast<size_t>(height + stretch - 1) * width + sampleColumn],
        sourcePixels[static_cast<size_t>(height - 1) * width + sampleColumn]);
    EXPECT_EQ(resultPixels[static_cast<size_t>(height + stretch - 2) * width + sampleColumn],
        sourcePixels[static_cast<size_t>(height - 1) * width + sampleColumn]);
}

/**
 * @tc.name: StretchInCoversWholeSnapshot
 * @tc.desc: A negative stretch paints the whole output; the snapshot is already one pixel smaller and its content
 * starts at the source origin.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInCoversWholeSnapshot, TestSize.Level1)
{
    constexpr int32_t width = 4;
    constexpr int32_t height = 3;
    auto image = MakeColumnStrip({ Drawing::Color::COLOR_RED, Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK },
        height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), width);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(resultPixels.size(), static_cast<size_t>(width) * height);

    EXPECT_NE(resultPixels[0], 0u);
    EXPECT_NE(resultPixels[width - 1], 0u);
    EXPECT_NE(resultPixels[static_cast<size_t>(height - 1) * width + width - 1], 0u);
}

/**
 * @tc.name: NearestSamplingRepeatsWholeColumns
 * @tc.desc: A negative stretch under NEAREST sampling keeps whole source columns, so the alternating strip collapses
 *           into runs of identical pixels instead of blended greys.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NearestSamplingRepeatsWholeColumns, TestSize.Level1)
{
    constexpr int32_t width = 9;
    constexpr int32_t height = 3;
    auto image = MakeColumnStrip({ Drawing::Color::COLOR_BLACK, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK },
        height);
    ASSERT_NE(image, nullptr);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -3.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), width);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(resultPixels.size(), static_cast<size_t>(width) * height);

    // Src 9 columns, painted width 9, right -3: content shrinks by 6/9 (centers map to 0.75, 2.25, 3.75, 5.25, 6.75,
    // 8.25, strictly inside columns 0, 2, 3, 5, 6, 8) and trailing columns clamp to source column 8.
    EXPECT_EQ(resultPixels[0], sourcePixels[0]);
    EXPECT_EQ(resultPixels[1], sourcePixels[2]);
    EXPECT_EQ(resultPixels[2], sourcePixels[3]);
    EXPECT_EQ(resultPixels[3], sourcePixels[5]);
    EXPECT_EQ(resultPixels[4], sourcePixels[6]);
    EXPECT_EQ(resultPixels[5], sourcePixels[8]);
    EXPECT_EQ(resultPixels[6], sourcePixels[8]);
    EXPECT_EQ(resultPixels[8], sourcePixels[8]);
    // NEAREST never blends, so every pixel matches one of the alternating source colours.
    for (auto pixel : resultPixels) {
        EXPECT_TRUE(pixel == sourcePixels[0] || pixel == sourcePixels[1]);
    }
}

/**
 * @tc.name: ContentFollowsSnapshotOrigin
 * @tc.desc: A positive stretch draws the snapshot at its captured origin inside the draw rect, so a clipped node keeps
 *           its content at the same offset instead of shifting by the stretch amount.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ContentFollowsSnapshotOrigin, TestSize.Level1)
{
    constexpr int32_t width = 4;
    constexpr int32_t height = 3;
    constexpr int32_t snapshotLeft = 4;
    constexpr int32_t dstWidth = width + snapshotLeft;
    auto image = MakeColumnStrip({ Drawing::Color::COLOR_RED, Drawing::Color::COLOR_GREEN, Drawing::Color::COLOR_WHITE,
                                     Drawing::Color::COLOR_BLACK },
        height);
    ASSERT_NE(image, nullptr);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = snapshotLeft;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    info.tranX = snapshotLeft;
    info.mat.Translate(snapshotLeft, 0.0f);
    info.materialDst = Drawing::RectF(0.0f, 0.0f, dstWidth, height);
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(dstWidth, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    Drawing::Rect dst { 0.0f, 0.0f, dstWidth, height };
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), dstWidth);
    auto resultPixels = ReadImagePixels(result);
    ASSERT_EQ(resultPixels.size(), static_cast<size_t>(dstWidth) * height);

    // The band in front of the snapshot repeats its first column, and the content starts at the snapshot origin.
    EXPECT_EQ(resultPixels[0], sourcePixels[0]);
    EXPECT_EQ(resultPixels[snapshotLeft], sourcePixels[0]);
    EXPECT_EQ(resultPixels[snapshotLeft + 1], sourcePixels[1]);
    EXPECT_EQ(resultPixels[dstWidth - 1], sourcePixels[width - 1]);
}

/**
 * @tc.name: SingleColumnImageStretches
 * @tc.desc: A one-pixel-wide snapshot still stretches; the band repeats its only column with the tile mode.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, SingleColumnImageStretches, TestSize.Level1)
{
    auto image = MakeColumnStrip({ Drawing::Color::COLOR_RED }, 5);
    ASSERT_NE(image, nullptr);
    ASSERT_EQ(image->GetWidth(), 1);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 2.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(3, 5);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, 1.0f, 5.0f };
    Drawing::Rect dst { 0.0f, 0.0f, 3.0f, 5.0f };
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 3);
    EXPECT_EQ(result->GetHeight(), 5);
    auto pixels = ReadImagePixels(result);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(3) * 5);
    // CLAMP repeats the only column into the two extra device pixels.
    EXPECT_EQ(pixels[0], sourcePixels[0]);
    EXPECT_EQ(pixels[1], sourcePixels[0]);
    EXPECT_EQ(pixels[2], sourcePixels[0]);
}

/**
 * @tc.name: SingleRowImageStretches
 * @tc.desc: A one-pixel-high snapshot still stretches; the band repeats its only row with the tile mode.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, SingleRowImageStretches, TestSize.Level1)
{
    auto image = MakeRowStrip({ Drawing::Color::COLOR_RED }, 5);
    ASSERT_NE(image, nullptr);
    ASSERT_EQ(image->GetHeight(), 1);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = 2.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);
    auto surface = MakeRasterSurface(5, 3);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, 5.0f, 1.0f };
    Drawing::Rect dst { 0.0f, 0.0f, 5.0f, 3.0f };
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 5);
    EXPECT_EQ(result->GetHeight(), 3);
    auto pixels = ReadImagePixels(result);
    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(5) * 3);
    // CLAMP repeats the only row into the two extra device rows.
    EXPECT_EQ(pixels[0], sourcePixels[0]);
    EXPECT_EQ(pixels[5], sourcePixels[0]);
    EXPECT_EQ(pixels[10], sourcePixels[0]);
}

/**
 * @tc.name: RotatedCanvasSkipsStretch
 * @tc.desc: A canvas matrix that is not a right-angle multiple returns the original image, matching the legacy guard.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, RotatedCanvasSkipsStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    info.mat.Set(Drawing::Matrix::SCALE_X, 0.70710678f);   // 45 degree rotation
    info.mat.Set(Drawing::Matrix::SKEW_X, -0.70710678f);
    info.mat.Set(Drawing::Matrix::SKEW_Y, 0.70710678f);
    info.mat.Set(Drawing::Matrix::SCALE_Y, 0.70710678f);
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect dst { 0.0f, 0.0f, 60.0f, 60.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst), image_);
}

/**
 * @tc.name: MissingGeometrySkipsStretch
 * @tc.desc: A canvas that never supplied its geometry keeps the image unstretched because the transform is unknown.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, MissingGeometrySkipsStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect dst { 0.0f, 0.0f, 54.0f, 50.0f };
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst), image_);
}

/**
 * @tc.name: NaNParamsSkipStretch
 * @tc.desc: A NaN stretch factor disables the filter and returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NaNParamsSkipStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = std::numeric_limits<float>::quiet_NaN();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: InfiniteParamsSkipStretch
 * @tc.desc: An infinite stretch factor disables the filter and returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InfiniteParamsSkipStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, src_), image_);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: ZeroGeometryHeightSkipsStretch
 * @tc.desc: A node height of zero alone keeps the image unstretched.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ZeroGeometryHeightSkipsStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.isPercent = true;
    params.right = 0.1f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInScalesBandsWithNodeScale
 * @tc.desc: Absolute bands are authored in node pixels, so a 2x node has to shrink twice as many device pixels.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInScalesBandsWithNodeScale, TestSize.Level1)
{
    constexpr int32_t width = 80;
    constexpr int32_t height = 20;
    std::vector<uint32_t> colors;
    colors.insert(colors.end(), 39, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), 40, Drawing::Color::COLOR_GREEN);
    colors.push_back(Drawing::Color::COLOR_BLACK);
    auto image = MakeColumnStrip(colors, height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -10.0f; // -10.0f: 10 node pixels, i.e. 20 device pixels at 2x
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    info.mat.SetScaleTranslate(2.0f, 2.0f, 0.0f, 0.0f); // 2x node scale
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), width);
    auto pixels = ReadImagePixels(result);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(width) * height);

    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    constexpr int32_t sampleRow = 5;
    const auto at = [&pixels](int32_t column) {
        return pixels[static_cast<size_t>(sampleRow) * width + column];
    };
    const auto sourceAt = [&sourcePixels](int32_t column) {
        return sourcePixels[static_cast<size_t>(sampleRow) * width + column];
    };
    // The content keeps its colour, and the band repeats the trailing column. Both sides come from the same RGBA
    // readback, so the comparison does not depend on the channel order.
    EXPECT_EQ(at(10), sourceAt(13));
    EXPECT_EQ(at(58), sourceAt(77));
    EXPECT_EQ(at(65), sourceAt(79));
}

/**
 * @tc.name: StretchInMapsBandsToRotatedAxis
 * @tc.desc: On a 90 degree canvas the local right band belongs to the device bottom, so the content shrinks in Y.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInMapsBandsToRotatedAxis, TestSize.Level1)
{
    constexpr int32_t width = 20;
    constexpr int32_t height = 80;
    std::vector<uint32_t> colors;
    colors.insert(colors.end(), 39, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), 40, Drawing::Color::COLOR_GREEN);
    colors.push_back(Drawing::Color::COLOR_BLACK);
    auto image = MakeRowStrip(colors, width);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -10.0f; // -10.0f: 10 node pixels along local +x, which is device +y after the rotation
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = height;
    info.geoHeight = width;
    info.mat.Set(Drawing::Matrix::SCALE_X, 0.0f);   // 90 degree rotation
    info.mat.Set(Drawing::Matrix::SKEW_X, -1.0f);
    info.mat.Set(Drawing::Matrix::SKEW_Y, 1.0f);
    info.mat.Set(Drawing::Matrix::SCALE_Y, 0.0f);
    info.mat.Set(Drawing::Matrix::TRANS_X, static_cast<float>(width));
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    ASSERT_EQ(result->GetWidth(), width);
    ASSERT_EQ(result->GetHeight(), height);
    auto pixels = ReadImagePixels(result);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(width) * height);

    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    constexpr int32_t sampleColumn = 5;
    const auto at = [&pixels](int32_t row) {
        return pixels[static_cast<size_t>(row) * width + sampleColumn];
    };
    const auto sourceAt = [&sourcePixels](int32_t row) {
        return sourcePixels[static_cast<size_t>(row) * width + sampleColumn];
    };
    // The band moved to the bottom, so the width is untouched and the shrunk content ends at row 70.
    EXPECT_EQ(at(10), sourceAt(11));
    EXPECT_EQ(at(68), sourceAt(77));
    EXPECT_EQ(at(75), sourceAt(79));
}

/**
 * @tc.name: StretchInMapsRightBandOnMirroredCanvas
 * @tc.desc: A horizontally mirrored node puts the local right band on the device left side.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInMapsRightBandOnMirroredCanvas, TestSize.Level1)
{
    constexpr int32_t width = 80;
    constexpr int32_t height = 20;
    std::vector<uint32_t> colors;
    colors.push_back(Drawing::Color::COLOR_BLACK);
    colors.insert(colors.end(), 39, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), 40, Drawing::Color::COLOR_GREEN);
    auto image = MakeColumnStrip(colors, height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -10.0f; // -10.0f: right band, which the mirror moves to the device left
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    info.mat.SetScaleTranslate(-1.0f, 1.0f, static_cast<float>(width), 0.0f); // horizontal mirror
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    auto pixels = ReadImagePixels(result);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(width) * height);

    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    constexpr int32_t sampleRow = 5;
    const auto rowBase = static_cast<size_t>(sampleRow) * width;
    // The overflow lands on the device left, so the first ten columns repeat the first column of the source.
    EXPECT_EQ(pixels[rowBase + 5], sourcePixels[rowBase]);
    EXPECT_EQ(pixels[rowBase + 15], sourcePixels[rowBase + 6]);
    EXPECT_EQ(pixels[rowBase + 75], sourcePixels[rowBase + 74]);
}

/**
 * @tc.name: StretchInMapsTopBandToDeviceTop
 * @tc.desc: A top band shrinks the snapshot from the device top, which is the local -y direction.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInMapsTopBandToDeviceTop, TestSize.Level1)
{
    constexpr int32_t width = 20;
    constexpr int32_t height = 80;
    std::vector<uint32_t> colors;
    colors.push_back(Drawing::Color::COLOR_BLACK);
    colors.insert(colors.end(), 39, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), 40, Drawing::Color::COLOR_GREEN);
    auto image = MakeRowStrip(colors, width);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.top = -10.0f; // -10.0f: top band, i.e. the local -y direction
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    auto pixels = ReadImagePixels(result);
    ASSERT_EQ(pixels.size(), static_cast<size_t>(width) * height);

    auto sourcePixels = ReadImagePixels(image);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    constexpr int32_t sampleColumn = 5;
    // The content starts at row 10, so the first ten rows repeat the first row.
    EXPECT_EQ(pixels[static_cast<size_t>(5) * width + sampleColumn], sourcePixels[sampleColumn]);
    EXPECT_EQ(pixels[static_cast<size_t>(15) * width + sampleColumn],
        sourcePixels[static_cast<size_t>(6) * width + sampleColumn]);
    EXPECT_EQ(pixels[static_cast<size_t>(79) * width + sampleColumn],
        sourcePixels[static_cast<size_t>(79) * width + sampleColumn]);
}

/**
 * @tc.name: PartialShearCanvasSkipsStretch
 * @tc.desc: Non-zero skew on a single axis or a singular matrix returns the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PartialShearCanvasSkipsStretch, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect dst { 0.0f, 0.0f, 60.0f, 50.0f };

    // skewX == 0, skewY != 0 (fails skewY 0/1/-1 check)
    auto shearFilter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo shearInfo;
    shearInfo.geoWidth = imageWidth_;
    shearInfo.geoHeight = imageHeight_;
    shearInfo.mat.Set(Drawing::Matrix::SCALE_X, 1.0f);
    shearInfo.mat.Set(Drawing::Matrix::SKEW_X, 0.0f);
    shearInfo.mat.Set(Drawing::Matrix::SKEW_Y, 0.5f);
    shearInfo.mat.Set(Drawing::Matrix::SCALE_Y, 1.0f);
    shearFilter->SetShaderFilterCanvasinfo(shearInfo);
    EXPECT_EQ(shearFilter->OnProcessImage(canvas, image_, src_, dst), image_);

    // scaleX == 0, scaleY != 0 with skewY == 0 (singular matrix fails Invert)
    auto singularFilter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo singularInfo;
    singularInfo.geoWidth = imageWidth_;
    singularInfo.geoHeight = imageHeight_;
    singularInfo.mat.Set(Drawing::Matrix::SCALE_X, 0.0f);
    singularInfo.mat.Set(Drawing::Matrix::SKEW_X, 1.0f);
    singularInfo.mat.Set(Drawing::Matrix::SKEW_Y, 0.0f);
    singularInfo.mat.Set(Drawing::Matrix::SCALE_Y, 1.0f);
    singularFilter->SetShaderFilterCanvasinfo(singularInfo);
    EXPECT_EQ(singularFilter->OnProcessImage(canvas, image_, src_, dst), image_);
}

/**
 * @tc.name: NegativeBottomOnlyStretchesIn
 * @tc.desc: A bottom-only negative stretch triggers the fourth negative check and shrinks vertically.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NegativeBottomOnlyStretchesIn, TestSize.Level1)
{
    constexpr int32_t width = 20;
    constexpr int32_t height = 60;
    auto image = MakeRowStrip(std::vector<uint32_t>(height, Drawing::Color::COLOR_RED), width);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = -10.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto result = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), width);
    EXPECT_EQ(result->GetHeight(), height);
}

/**
 * @tc.name: DisjointClipBoundsReturnsOriginal
 * @tc.desc: Clip bounds that do not intersect node bounds return the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, DisjointClipBoundsReturnsOriginal, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    info.tranX = 100.0f;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: PercentStretchReusedInstanceProducesIdenticalOutput
 * @tc.desc: Reusing one percent filter instance twice does not re-scale bands or trigger overshrink fallback.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PercentStretchReusedInstanceProducesIdenticalOutput, TestSize.Level1)
{
    constexpr int32_t width = 200;
    constexpr int32_t height = 4;
    constexpr int32_t halfWidth = 100;
    constexpr float rightPercent = -0.1f;
    std::vector<uint32_t> colors;
    colors.insert(colors.end(), halfWidth, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), width - halfWidth - 1, Drawing::Color::COLOR_GREEN);
    colors.push_back(Drawing::Color::COLOR_BLACK);
    auto image = MakeColumnStrip(colors, height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = rightPercent;
    params.isPercent = true;
    params.tileMode = static_cast<int32_t>(Drawing::TileMode::CLAMP);
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    auto first = filter->OnProcessImage(canvas, image, src, src);
    auto second = filter->OnProcessImage(canvas, image, src, src);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    EXPECT_NE(first, image);
    EXPECT_NE(second, image);
    EXPECT_FLOAT_EQ(filter->right_, rightPercent);
    EXPECT_TRUE(filter->isPercent_);

    auto sourcePixels = ReadImagePixels(image);
    auto firstPixels = ReadImagePixels(first);
    auto secondPixels = ReadImagePixels(second);
    ASSERT_EQ(sourcePixels.size(), static_cast<size_t>(width) * height);
    EXPECT_EQ(firstPixels, secondPixels);
    ASSERT_EQ(secondPixels.size(), sourcePixels.size());
    constexpr int32_t sampleRow = 1;
    const auto rowBase = static_cast<size_t>(sampleRow) * width;
    EXPECT_EQ(secondPixels[rowBase + 0], sourcePixels[0]);
    EXPECT_EQ(secondPixels[rowBase + 88], sourcePixels[0]);
    EXPECT_EQ(secondPixels[rowBase + 91], sourcePixels[halfWidth]);
    EXPECT_EQ(secondPixels[rowBase + 177], sourcePixels[halfWidth]);
    EXPECT_EQ(secondPixels[rowBase + 180], sourcePixels[width - 1]);
    EXPECT_EQ(secondPixels[rowBase + 199], sourcePixels[width - 1]);
}

/**
 * @tc.name: MixedSignAndNonFiniteBranchesReturnOriginal
 * @tc.desc: Non-finite top/right/bottom and every mixed-sign axis combination return the original image.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, MixedSignAndNonFiniteBranchesReturnOriginal, TestSize.Level1)
{
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::CanvasInfo info;
    info.geoWidth = imageWidth_;
    info.geoHeight = imageHeight_;
    info.materialDst = dst_;

    const float nanVal = std::numeric_limits<float>::quiet_NaN();
    for (int i = 0; i < 3; ++i) {
        Drawing::GEPixelStretchShaderFilterParams nanParams;
        if (i == 0) {
            nanParams.top = nanVal;
        } else if (i == 1) {
            nanParams.right = nanVal;
        } else {
            nanParams.bottom = nanVal;
        }
        auto filter = std::make_shared<GEPixelStretchShaderFilter>(nanParams);
        filter->SetShaderFilterCanvasinfo(info);
        EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
    }

    const Drawing::GEPixelStretchShaderFilterParams mixedCases[] = {
        { -2.0f, 2.0f, 0.0f, 0.0f, 0, false },
        { -2.0f, 0.0f, 2.0f, 0.0f, 0, false },
        { -2.0f, 0.0f, 0.0f, 2.0f, 0, false },
        { 2.0f, -2.0f, 0.0f, 0.0f, 0, false },
        { 2.0f, 0.0f, -2.0f, 0.0f, 0, false },
        { 2.0f, 0.0f, 0.0f, -2.0f, 0, false },
    };
    for (const auto& params : mixedCases) {
        auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
        filter->SetShaderFilterCanvasinfo(info);
        EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
    }
}

/**
 * @tc.name: Rotated270AndScaled90Branches
 * @tc.desc: 270-degree rotation passes skewY == -1 check; 2x scaled 90-degree rotation triggers skewY guard.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, Rotated270AndScaled90Branches, TestSize.Level1)
{
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);

    Drawing::CanvasInfo rot270Info;
    rot270Info.geoWidth = imageWidth_;
    rot270Info.geoHeight = imageHeight_;
    rot270Info.mat.Rotate(270.0f, 25.0f, 25.0f);
    rot270Info.materialDst = dst_;
    filter->SetShaderFilterCanvasinfo(rot270Info);
    auto rotated = filter->OnProcessImage(canvas, image_, src_, dst_);
    ASSERT_NE(rotated, nullptr);
    EXPECT_NE(rotated, image_);

    Drawing::CanvasInfo scaled90Info;
    scaled90Info.geoWidth = imageWidth_;
    scaled90Info.geoHeight = imageHeight_;
    scaled90Info.mat.SetMatrix(0.0f, -2.0f, 100.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    scaled90Info.materialDst = dst_;
    filter->SetShaderFilterCanvasinfo(scaled90Info);
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: PositiveStretchAxisOrBranchesDrawDst
 * @tc.desc: Top-only, right-only, and bottom-only positive stretches each enter the positive DrawPixelStretch branch.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PositiveStretchAxisOrBranchesDrawDst, TestSize.Level1)
{
    auto image = MakeColumnStrip(std::vector<uint32_t>(20, Drawing::Color::COLOR_RED), 20);
    ASSERT_NE(image, nullptr);
    Drawing::Rect src { 0.0f, 0.0f, 20.0f, 20.0f };
    Drawing::Rect dst { -4.0f, -4.0f, 24.0f, 24.0f };
    auto surface = MakeRasterSurface(28, 28);
    PixelStretchTestCanvas canvas(surface.get());

    Drawing::CanvasInfo info;
    info.geoWidth = 20.0f;
    info.geoHeight = 20.0f;
    info.materialDst = dst;

    const Drawing::GEPixelStretchShaderFilterParams axisCases[] = {
        { 0.0f, 4.0f, 0.0f, 0.0f, static_cast<int32_t>(Drawing::TileMode::CLAMP), false },
        { 0.0f, 0.0f, 4.0f, 0.0f, static_cast<int32_t>(Drawing::TileMode::CLAMP), false },
        { 0.0f, 0.0f, 0.0f, 4.0f, static_cast<int32_t>(Drawing::TileMode::CLAMP), false },
    };
    for (const auto& params : axisCases) {
        auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
        filter->SetShaderFilterCanvasinfo(info);
        auto result = filter->OnProcessImage(canvas, image, src, dst);
        ASSERT_NE(result, nullptr);
        EXPECT_NE(result, image);
        EXPECT_EQ(result->GetWidth(), 28);
        EXPECT_EQ(result->GetHeight(), 28);
    }
}

/**
 * @tc.name: StretchInPlacesContentAtMaterialDstOffset
 * @tc.desc: Negative stretch honors non-zero materialDst translation when placing stretched pixels into dst.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInPlacesContentAtMaterialDstOffset, TestSize.Level1)
{
    constexpr int32_t width = 20;
    constexpr int32_t height = 4;
    std::vector<uint32_t> colors(10, Drawing::Color::COLOR_RED);
    colors.insert(colors.end(), 9, Drawing::Color::COLOR_GREEN);
    colors.push_back(Drawing::Color::COLOR_BLACK);
    auto image = MakeColumnStrip(colors, height);
    ASSERT_NE(image, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = -2.0f;
    params.tileMode = static_cast<int32_t>(Drawing::TileMode::CLAMP);
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);

    Drawing::Rect src { 0.0f, 0.0f, width, height };
    Drawing::Rect dst { 5.0f, 3.0f, 5.0f + width, 3.0f + height };
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    info.tranX = 5.0f;
    info.tranY = 3.0f;
    info.mat.Translate(5.0f, 3.0f);
    info.materialDst = dst;
    filter->SetShaderFilterCanvasinfo(info);

    auto surface = MakeRasterSurface(width, height);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image, src, dst);
    ASSERT_NE(result, nullptr);
    EXPECT_NE(result, image);
    EXPECT_EQ(result->GetWidth(), width);
    EXPECT_EQ(result->GetHeight(), height);

    auto srcPixels = ReadImagePixels(image);
    auto dstPixels = ReadImagePixels(result);
    ASSERT_EQ(dstPixels.size(), static_cast<size_t>(width) * height);
    EXPECT_EQ(dstPixels[0], srcPixels[0]);
    EXPECT_EQ(dstPixels[18], srcPixels[width - 1]);
    EXPECT_EQ(dstPixels[19], srcPixels[width - 1]);
}

/**
 * @tc.name: CalcInverseRotateMatrixSingularMatrixFallsBack
 * @tc.desc: Singular matrix in CalcInverseRotateMatrix hits the invert failure branch and returns identity.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, CalcInverseRotateMatrixSingularMatrixFallsBack, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = 4.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::Matrix singularMat;
    singularMat.SetScale(0.0f, 0.0f);
    Drawing::Rect bounds(0.0f, 0.0f, imageWidth_, imageHeight_);
    Drawing::Matrix inverseMat = filter->CalcInverseRotateMatrix(singularMat, bounds);
    EXPECT_TRUE(inverseMat.IsIdentity());
}

/**
 * @tc.name: OffscreenMakeSurfaceFailureReturnsNull
 * @tc.desc: When MakeSurface fails under valid normal dst dimensions, OnProcessImage returns nullptr instead of src.
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, OffscreenMakeSurfaceFailureReturnsNull, TestSize.Level1)
{
    constexpr int32_t width = 100;
    constexpr int32_t height = 100;
    constexpr float rightStretch = 20.0f;
    auto sourceSurface = MakeRasterSurface(width, height);
    ASSERT_NE(sourceSurface, nullptr);
    auto sourceImage = sourceSurface->GetImageSnapshot();
    ASSERT_NE(sourceImage, nullptr);

    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = rightStretch;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    Drawing::CanvasInfo info;
    info.geoWidth = width;
    info.geoHeight = height;
    info.materialDst = Drawing::RectF(0.0f, 0.0f, width + rightStretch, height);
    filter->SetShaderFilterCanvasinfo(info);

    Drawing::Surface unbackedSurface;
    PixelStretchTestCanvas failCanvas(&unbackedSurface);
    Drawing::Rect src { 0.0f, 0.0f, width, height };
    Drawing::Rect dst { 0.0f, 0.0f, width + rightStretch, height };
    EXPECT_EQ(filter->OnProcessImage(failCanvas, sourceImage, src, dst), nullptr);

    auto validSurface = MakeRasterSurface(width + static_cast<int32_t>(rightStretch), height);
    ASSERT_NE(validSurface, nullptr);
    PixelStretchTestCanvas validCanvas(validSurface.get());
    auto controlResult = filter->OnProcessImage(validCanvas, sourceImage, src, dst);
    ASSERT_NE(controlResult, nullptr);
    EXPECT_EQ(controlResult->GetWidth(), width + static_cast<int32_t>(rightStretch));
}

} // namespace Rosen
} // namespace OHOS
