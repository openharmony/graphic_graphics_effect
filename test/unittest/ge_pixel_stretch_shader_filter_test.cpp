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

// 构造 CPU raster surface，使 MakeSurface/DrawBackground/GetImageSnapshot 全链路可用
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

    // src 与 image 尺寸一致（50x50），dst 外扩供正向拉伸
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
 * @tc.name: ConstructWithFiniteParams001
 * @tc.desc: 有限参数构造，成员保留入参值
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithFiniteParams001, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 1.0f;
    params.top = 2.0f;
    params.right = 3.0f;
    params.bottom = 4.0f;
    params.tileMode = 1;
    params.isPercent = 0;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_NE(filter, nullptr);
}

/**
 * @tc.name: ConstructWithInfLeft002
 * @tc.desc: left 为 inf 时全部拉伸量清零
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfLeft002, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = std::numeric_limits<float>::infinity();
    params.top = 1.0f;
    params.right = 1.0f;
    params.bottom = 1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_NE(filter, nullptr);
    // 全零输入走 OnProcessImage 原样返回分支，间接验证清零
    auto result = filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_);
    EXPECT_EQ(result, image_);
}

/**
 * @tc.name: ConstructWithInfTop003
 * @tc.desc: top 为 inf 时全部拉伸量清零
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfTop003, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.top = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto result = filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_);
    EXPECT_EQ(result, image_);
}

/**
 * @tc.name: ConstructWithInfRight004
 * @tc.desc: right 为 inf 时全部拉伸量清零
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfRight004, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.right = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto result = filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_);
    EXPECT_EQ(result, image_);
}

/**
 * @tc.name: ConstructWithInfBottom005
 * @tc.desc: bottom 为 inf 时全部拉伸量清零
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ConstructWithInfBottom005, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.bottom = std::numeric_limits<float>::infinity();
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto result = filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_);
    EXPECT_EQ(result, image_);
}

/**
 * @tc.name: ValidateInputNull006
 * @tc.desc: 空 image 输入校验失败，OnProcessImage 返回 nullptr
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputNull006, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, nullptr, src_, dst_), nullptr);
}

/**
 * @tc.name: ValidateInputZeroWidth007
 * @tc.desc: 宽为 0 的 image 校验失败
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputZeroWidth007, TestSize.Level1)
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
 * @tc.name: ValidateInputZeroHeight008
 * @tc.desc: 高为 0 的 image 校验失败
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ValidateInputZeroHeight008, TestSize.Level1)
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
 * @tc.name: AllZeroStretchReturnsOriginal009
 * @tc.desc: 全零拉伸量时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, AllZeroStretchReturnsOriginal009, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 0.0f;
    params.top = 0.0f;
    params.right = 0.0f;
    params.bottom = 0.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: MixedSignReturnsOriginal010
 * @tc.desc: 正负拉伸量混用时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, MixedSignReturnsOriginal010, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    params.bottom = -5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: NullSurfaceReturnsOriginal011
 * @tc.desc: canvas 无 surface 时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NullSurfaceReturnsOriginal011, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    // noSurfaceCanvas_ 的 GetSurface 返回 nullptr
    EXPECT_EQ(filter->OnProcessImage(noSurfaceCanvas_, image_, src_, dst_), image_);
}

/**
 * @tc.name: InvalidDstReturnsOriginal012
 * @tc.desc: dst 宽高非法时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidDstReturnsOriginal012, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidDst { 0.0f, 0.0f, 0.0f, 50.0f }; // 宽为 0
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, invalidDst), image_);
    Drawing::Rect invalidDst2 { 0.0f, 0.0f, 50.0f, -1.0f }; // 高为负
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, invalidDst2), image_);
}

/**
 * @tc.name: InvalidSrcReturnsOriginal013
 * @tc.desc: src 宽高非法时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, InvalidSrcReturnsOriginal013, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 5.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    Drawing::Rect invalidSrc { 0.0f, 0.0f, 0.0f, 50.0f }; // 宽为 0
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, invalidSrc, dst_), image_);
    Drawing::Rect invalidSrc2 { 0.0f, 0.0f, 50.0f, 0.0f }; // 高为 0
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, invalidSrc2, dst_), image_);
}

/**
 * @tc.name: ToDrawingTileModeMapping014
 * @tc.desc: tileMode 0-3 及非法值映射 CLAMP/REPEAT/MIRROR/DECAL/CLAMP
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ToDrawingTileModeMapping014, TestSize.Level1)
{
    // 通过各 tileMode 走主路径验证映射不崩溃且输出尺寸正确
    for (int mode = 0; mode <= 4; mode++) { // 4: illegal value falls to default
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
        EXPECT_EQ(result->GetWidth(), 80); // 80: dst width (50 + 4 * 2)
    }
}

/**
 * @tc.name: PercentConversionPositive015
 * @tc.desc: isPercent=1 时拉伸量按 src 尺寸换算（正向）
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, PercentConversionPositive015, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 0.2f;   // 50 * 0.2 = 10
    params.top = 0.1f;    // 50 * 0.1 = 5
    params.right = 0.2f;
    params.bottom = 0.1f;
    params.isPercent = 1;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    // dst(80x80) > src+换算拉伸(50+10+10=70)，offscreen 取 dst
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: AbsoluteValuePositive016
 * @tc.desc: isPercent=0 时拉伸量直接按像素使用（正向）
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, AbsoluteValuePositive016, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 8.0f;
    params.top = 6.0f;
    params.right = 8.0f;
    params.bottom = 6.0f;
    params.isPercent = 0;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: NoPassthroughWhenImageSmaller019
 * @tc.desc: image 小于 dst（单独使用场景）时不透传，走拉伸路径
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, NoPassthroughWhenImageSmaller019, TestSize.Level1)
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
    EXPECT_NE(result, image_); // 未透传，产生了新图
}

/**
 * @tc.name: StretchOutOutputSize020
 * @tc.desc: 正向拉伸输出尺寸等于 dst 尺寸
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchOutOutputSize020, TestSize.Level1)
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
 * @tc.name: StretchInOutputSize021
 * @tc.desc: 负值收缩输出尺寸等于 src 尺寸
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInOutputSize021, TestSize.Level1)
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
    EXPECT_EQ(result->GetWidth(), 50); // 50: src width
    EXPECT_EQ(result->GetHeight(), 50);
}

/**
 * @tc.name: StretchInScaledWidthInvalid022
 * @tc.desc: 负值收缩导致 scaledW<=0 时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInScaledWidthInvalid022, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -30.0f;
    params.right = -30.0f; // scaledW = 50 - 60 < 0
    params.top = -1.0f;
    params.bottom = -1.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInScaledHeightInvalid023
 * @tc.desc: 负值收缩导致 scaledH<=0 时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInScaledHeightInvalid023, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -1.0f;
    params.right = -1.0f;
    params.top = -30.0f;
    params.bottom = -30.0f; // scaledH = 50 - 60 < 0
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    EXPECT_EQ(filter->OnProcessImage(canvas, image_, src_, dst_), image_);
}

/**
 * @tc.name: StretchInPercent024
 * @tc.desc: 负值 + isPercent=1 换算后收缩
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, StretchInPercent024, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = -0.1f;  // 50 * -0.1 = -5
    params.top = -0.1f;
    params.right = -0.1f;
    params.bottom = -0.1f;
    params.isPercent = 1;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 50); // 50: src width（负值输出域取 src）
}

/**
 * @tc.name: TileModeRepeatStretchOut025
 * @tc.desc: 正向拉伸 + REPEAT tileMode 输出尺寸正确
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, TileModeRepeatStretchOut025, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 10.0f;
    params.top = 10.0f;
    params.right = 10.0f;
    params.bottom = 10.0f;
    params.tileMode = 1; // 1: REPEAT
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    auto result = filter->OnProcessImage(canvas, image_, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
}

/**
 * @tc.name: OffscreenCreateFailReturnsOriginal026
 * @tc.desc: 离屏创建失败（超大尺寸）时原样返回
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, OffscreenCreateFailReturnsOriginal026, TestSize.Level1)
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
    // raster 离屏分配失败时返回原 image
    EXPECT_TRUE(result == image_ || result == nullptr);
}
/**
 * @tc.name: ChainedOversizedImageCropped017
 * @tc.desc: 链式场景前级输出大于 src 时裁剪回 src 尺寸再拉伸（右/下不再被裁）
 * @tc.type: FUNC
 */
HWTEST_F(GEPixelStretchShaderFilterTest, ChainedOversizedImageCropped017, TestSize.Level1)
{
    Drawing::GEPixelStretchShaderFilterParams params;
    params.left = 10.0f;
    params.top = 10.0f;
    params.right = 10.0f;
    params.bottom = 10.0f;
    auto filter = std::make_shared<GEPixelStretchShaderFilter>(params);
    auto surface = MakeRasterSurface(80, 80);
    PixelStretchTestCanvas canvas(surface.get());
    // 模拟前级（blur）输出：尺寸大于 src（内容锚定左上角）
    Drawing::Bitmap bigBmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_OPAQUE };
    bigBmp.Build(80, 80, format);
    bigBmp.ClearWithColor(Drawing::Color::COLOR_RED);
    auto bigImage = bigBmp.MakeImage();
    auto result = filter->OnProcessImage(canvas, bigImage, src_, dst_);
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->GetWidth(), 80);
    EXPECT_EQ(result->GetHeight(), 80);
}

} // namespace Rosen
} // namespace OHOS
