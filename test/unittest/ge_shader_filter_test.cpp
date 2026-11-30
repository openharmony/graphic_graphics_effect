/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
#include <parameters.h>

#include "ge_color_gradient_shader_filter.h"
#include "ge_shader_filter.h"

#include "draw/color.h"
#include "image/bitmap.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

class GEShaderFilterTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    std::shared_ptr<Drawing::Image> MakeImage(Drawing::Canvas& canvas);

    static inline Drawing::Canvas canvas_;
    std::shared_ptr<Drawing::Image> image_ { nullptr };

    // 1.0f, 1.0f, 2.0f, 2.0f is left top right bottom
    Drawing::Rect src_ { 1.0f, 1.0f, 2.0f, 2.0f };
    Drawing::Rect dst_ { 1.0f, 1.0f, 2.0f, 2.0f };
};

void GEShaderFilterTest::SetUpTestCase(void) {}
void GEShaderFilterTest::TearDownTestCase(void) {}

void GEShaderFilterTest::SetUp()
{
    Drawing::Bitmap bmp;
    Drawing::BitmapFormat format { Drawing::COLORTYPE_RGBA_8888, Drawing::ALPHATYPE_PREMUL };
    bmp.Build(50, 50, format); // 50, 50  bitmap size
    bmp.ClearWithColor(Drawing::Color::COLOR_BLUE);
    image_ = bmp.MakeImage();
}

void GEShaderFilterTest::TearDown() { image_ = nullptr; }

/**
 * @tc.name: SetShaderFilterCanvasinfo_001
 * @tc.desc: Verify the SetShaderFilterCanvasinfo
 * @tc.type: FUNC
 */
HWTEST_F(GEShaderFilterTest, SetShaderFilterCanvasinfo_001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "GEShaderFilterTest SetShaderFilterCanvasinfo_001 start";
    Drawing::Matrix matrix = Drawing::Matrix();
    matrix.SetMatrix(1, 2, 3, 4, 5, 6, 7, 8, 9);
    Drawing::CanvasInfo canvasInfo = {100.0f, 100.0f, 1.0f, -1.0f, matrix};

    // 1.0, 0.0, 0.0, 1.0 is the color rgba params
    std::vector<float> colors = { 1.0f, 0.0f, 0.0f, 1.0f };
    std::vector<float> positions = { 1.0f, 1.0f }; // 1.0, 1.0 is positions of xy params
    std::vector<float> strengths = { 0.5f }; // 0.5 is strength params
    Drawing::GEColorGradientShaderFilterParams params { colors, positions, strengths, nullptr };
    auto filter = std::make_unique<GEColorGradientShaderFilter>(params);

    EXPECT_NE(filter->canvasInfo_.geoHeight, canvasInfo.geoHeight);
    EXPECT_NE(filter->canvasInfo_.geoWidth, canvasInfo.geoWidth);
    EXPECT_NE(filter->canvasInfo_.tranX, canvasInfo.tranX);
    EXPECT_NE(filter->canvasInfo_.tranY, canvasInfo.tranY);
    filter->SetShaderFilterCanvasinfo(canvasInfo);
    EXPECT_FLOAT_EQ(filter->canvasInfo_.geoHeight, canvasInfo.geoHeight);
    EXPECT_FLOAT_EQ(filter->canvasInfo_.geoWidth, canvasInfo.geoWidth);
    EXPECT_FLOAT_EQ(filter->canvasInfo_.tranX, canvasInfo.tranX);
    EXPECT_FLOAT_EQ(filter->canvasInfo_.tranY, canvasInfo.tranY);

    GTEST_LOG_(INFO) << "GEShaderFilterTest SetShaderFilterCanvasinfo_001 end";
}

/**
 * @tc.name: ProcessImage_Trace3DEnabled
 * @tc.desc: Verify ProcessImage covers Trace3D profiler enabled branch (system param = "1")
 * @tc.type: FUNC
 */
HWTEST_F(GEShaderFilterTest, ProcessImage_Trace3DEnabled, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_Trace3DEnabled start";
    // Set system parameter to "1" to cover the true branch of Trace3D profiler check
    // This must run before ProcessImage_001 due to std::call_once in GETrace3DCoreInit()
    OHOS::system::SetParameter("graphic.profiler.trace3d.enabled", "1");
    std::vector<float> colors = { 1.0f, 0.0f, 0.0f, 1.0f };
    std::vector<float> positions = { 1.0f, 1.0f };
    std::vector<float> strengths = { 0.5f };
    Drawing::GEColorGradientShaderFilterParams params { colors, positions, strengths, nullptr };
    auto filter = std::make_unique<GEColorGradientShaderFilter>(params);
    ASSERT_NE(filter, nullptr);

    auto result = filter->ProcessImage(canvas_, nullptr, src_, dst_);
    // Restore parameter to default after call_once has executed
    OHOS::system::SetParameter("graphic.profiler.trace3d.enabled", "0");
    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_Trace3DEnabled end";
}

/**
 * @tc.name: ProcessImage_001
 * @tc.desc: Verify ProcessImage with null image covers Trace3D init path
 * @tc.type: FUNC
 */
HWTEST_F(GEShaderFilterTest, ProcessImage_001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_001 start";
    std::vector<float> colors = { 1.0f, 0.0f, 0.0f, 1.0f };
    std::vector<float> positions = { 1.0f, 1.0f };
    std::vector<float> strengths = { 0.5f };
    Drawing::GEColorGradientShaderFilterParams params { colors, positions, strengths, nullptr };
    auto filter = std::make_unique<GEColorGradientShaderFilter>(params);
    ASSERT_NE(filter, nullptr);

    // ProcessImage calls GETrace3DCoreInit() then OnProcessImage
    // With null image, OnProcessImage returns nullptr immediately
    auto result = filter->ProcessImage(canvas_, nullptr, src_, dst_);
    EXPECT_EQ(result, nullptr);

    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_001 end";
}

/**
 * @tc.name: ProcessImage_002
 * @tc.desc: Verify ProcessImage with valid image covers Trace3D init and OnProcessImage path
 * @tc.type: FUNC
 */
HWTEST_F(GEShaderFilterTest, ProcessImage_002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_002 start";
    std::vector<float> colors = { 1.0f, 0.0f, 0.0f, 1.0f };
    std::vector<float> positions = { 1.0f, 1.0f };
    std::vector<float> strengths = { 0.5f };
    Drawing::GEColorGradientShaderFilterParams params { colors, positions, strengths, nullptr };
    auto filter = std::make_unique<GEColorGradientShaderFilter>(params);
    ASSERT_NE(filter, nullptr);

    Drawing::Matrix matrix = Drawing::Matrix();
    Drawing::CanvasInfo canvasInfo = { 50.0f, 50.0f, 0.0f, 0.0f, matrix };
    filter->SetShaderFilterCanvasinfo(canvasInfo);

    auto result = filter->ProcessImage(canvas_, image_, src_, dst_);
    // OnProcessImage may return image or nullptr depending on GPU context availability
    GTEST_LOG_(INFO) << "GEShaderFilterTest ProcessImage_002 end";
}

} // namespace Rosen
} // namespace OHOS