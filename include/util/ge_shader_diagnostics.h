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

#ifndef GRAPHICS_EFFECT_SHADER_DIAGNOSTICS_H
#define GRAPHICS_EFFECT_SHADER_DIAGNOSTICS_H

#include <memory>
#include <string>

#include "effect/runtime_effect.h"
#include "ge_common.h"
#include "ge_source_location.h"

namespace OHOS {
namespace Rosen {

constexpr const char* GE_SHADER_DIAGNOSTICS_OUT_DIR = "/data/service/el0/render_service/";

/**
 * @brief Creates a RuntimeEffect for shader with optional diagnostics tracking.
 *
 * This function wraps Drawing::RuntimeEffect::CreateForShader to provide:
 * - Runtime-controlled diagnostics: disabled by default, enabled via the system
 *   property "persist.sys.graphic.geShaderDiagnosticsEnabled" (set to "1" to enable)
 * - When diagnostics are disabled (default), this function forwards directly to
 *   Drawing::RuntimeEffect::CreateForShader with minimal overhead (a static bool check).
 * - Shader naming: the created effect always carries a runtime shader name in the
 *   form "fileName:line" derived from srcLoc (any caller-supplied RuntimeEffectOptions
 *   name is overridden), so each shader can be identified by its source location.
 *
 * @param shaderSrc The shader source code string
 * @param srcLoc Source location captured at call site (default: GESourceLocation::Current())
 * @return std::shared_ptr<Drawing::RuntimeEffect> Whatever the upstream
 *         Drawing::RuntimeEffect::CreateForShader returns. This wrapper adds no
 *         semantics of its own — it only optionally writes diagnostics files.
 *
 * @note When the runtime property is enabled:
 *       1. Compute SHA256 digest of the shader source
 *       2. Atomically write per-hash files using O_CREAT|O_EXCL (no cross-process contention):
 *          - /data/service/el0/render_service/ge_shader_diagnostics.{hash}.csv  (file,function,line,srcLen)
 *          - /data/service/el0/render_service/ge_shader_diagnostics.{hash}.sksl (shader source)
 *       3. If files already exist (same hash from another process), skip writing.
 *          Only the first process to encounter a given shader hash records its source
 *          location; subsequent encounters across processes are silently skipped.
 *
 * @note When the runtime property is disabled (default), this function forwards directly to
 *       Drawing::RuntimeEffect::CreateForShader with no diagnostics overhead beyond a
 *       static bool check.
 */
GE_EXPORT std::shared_ptr<Drawing::RuntimeEffect> GECreateRuntimeEffectForShader(
    const std::string& shaderSrc, const GESourceLocation& srcLoc = GESourceLocation::Current());

/**
 * @brief Overload that accepts RuntimeEffectOptions.
 *
 * Same diagnostics and shader-naming behavior as the two-parameter version above
 * (the caller-supplied options.name is overridden with the "fileName:line" name
 * derived from srcLoc).
 *
 * @param shaderSrc The shader source code string
 * @param options RuntimeEffectOptions (forceNoInline, useAF, useHighpLocalCoords)
 * @param srcLoc Source location captured at call site (default: GESourceLocation::Current())
 * @return std::shared_ptr<Drawing::RuntimeEffect> Whatever the upstream
 *         Drawing::RuntimeEffect::CreateForShader returns. This wrapper adds no
 *         semantics of its own — it only optionally writes diagnostics files.
 */
GE_EXPORT std::shared_ptr<Drawing::RuntimeEffect> GECreateRuntimeEffectForShader(const std::string& shaderSrc,
    const Drawing::RuntimeEffectOptions& options, const GESourceLocation& srcLoc = GESourceLocation::Current());

/**
 * @brief Test-only override to force-enable or force-disable shader diagnostics.
 *
 * @warning UNIT TEST ONLY. Do not call from production code. The override state is
 * a process-global mutable variable with no synchronization — safe only because
 * the unit test runner is single-threaded. Adding locks to protect it in production
 * would waste performance on a path that must stay cheap.
 *
 * Bypasses the runtime property check:
 * - enabled=true  → diagnostics forced on.
 * - enabled=false → diagnostics forced off (does NOT fall back to the property).
 * Must be cleared via GEClearShaderDiagnosticsOverrideForTest after each test to
 * avoid leaking state into subsequent tests.
 *
 * @param enabled True to force-enable diagnostics, false to force-disable diagnostics.
 */
void GESetShaderDiagnosticsEnabledForTest(bool enabled);

/**
 * @brief Test-only: clear the override set by GESetShaderDiagnosticsEnabledForTest.
 *
 * @warning UNIT TEST ONLY. See GESetShaderDiagnosticsEnabledForTest for rationale.
 *
 * After this call, diagnostics are governed solely by the runtime property
 * "persist.sys.graphic.geShaderDiagnosticsEnabled". Tests that force-disabled
 * diagnostics must clear the override to restore runtime-property control.
 */
void GEClearShaderDiagnosticsOverrideForTest();

} // namespace Rosen
} // namespace OHOS

#endif // GRAPHICS_EFFECT_SHADER_DIAGNOSTICS_H