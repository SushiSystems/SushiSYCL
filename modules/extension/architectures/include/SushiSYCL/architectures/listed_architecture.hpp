/**************************************************************************/
/* listed_architecture.hpp                                                */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file listed_architecture.hpp
 * @brief Turns the number a device answers into an enumerator.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/architectures/architecture.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Returns the architecture @p number names, or `unknown` for one the list lacks.
    [[nodiscard]] constexpr sycl::ext::oneapi::experimental::architecture
    listed_architecture(std::uint64_t number) noexcept
    {
        using sycl::ext::oneapi::experimental::architecture;
        const auto found = static_cast<architecture>(number);
        // The switch has no default, so the compiler reports an enumerator that it lacks.
        switch (found)
        {
            case architecture::x86_64:
            case architecture::intel_cpu_spr:
            case architecture::intel_cpu_gnr:
            case architecture::intel_cpu_dmr:
            case architecture::intel_gpu_bdw:
            case architecture::intel_gpu_skl:
            case architecture::intel_gpu_kbl:
            case architecture::intel_gpu_cfl:
            case architecture::intel_gpu_apl:
            case architecture::intel_gpu_glk:
            case architecture::intel_gpu_whl:
            case architecture::intel_gpu_aml:
            case architecture::intel_gpu_cml:
            case architecture::intel_gpu_icllp:
            case architecture::intel_gpu_ehl:
            case architecture::intel_gpu_tgllp:
            case architecture::intel_gpu_rkl:
            case architecture::intel_gpu_adl_s:
            case architecture::intel_gpu_adl_p:
            case architecture::intel_gpu_adl_n:
            case architecture::intel_gpu_dg1:
            case architecture::intel_gpu_acm_g10:
            case architecture::intel_gpu_acm_g11:
            case architecture::intel_gpu_acm_g12:
            case architecture::intel_gpu_pvc:
            case architecture::intel_gpu_pvc_vg:
            case architecture::intel_gpu_mtl_u:
            case architecture::intel_gpu_mtl_h:
            case architecture::intel_gpu_arl_h:
            case architecture::intel_gpu_bmg_g21:
            case architecture::intel_gpu_bmg_g31:
            case architecture::intel_gpu_lnl_m:
            case architecture::intel_gpu_ptl_h:
            case architecture::intel_gpu_ptl_u:
            case architecture::intel_gpu_wcl:
            case architecture::intel_gpu_nvl_s:
            case architecture::intel_gpu_nvl_u:
            case architecture::intel_gpu_nvl_p:
            case architecture::intel_gpu_cri:
            case architecture::nvidia_gpu_sm_50:
            case architecture::nvidia_gpu_sm_52:
            case architecture::nvidia_gpu_sm_53:
            case architecture::nvidia_gpu_sm_60:
            case architecture::nvidia_gpu_sm_61:
            case architecture::nvidia_gpu_sm_62:
            case architecture::nvidia_gpu_sm_70:
            case architecture::nvidia_gpu_sm_72:
            case architecture::nvidia_gpu_sm_75:
            case architecture::nvidia_gpu_sm_80:
            case architecture::nvidia_gpu_sm_86:
            case architecture::nvidia_gpu_sm_87:
            case architecture::nvidia_gpu_sm_89:
            case architecture::nvidia_gpu_sm_90:
            case architecture::nvidia_gpu_sm_90a:
            case architecture::amd_gpu_gfx700:
            case architecture::amd_gpu_gfx701:
            case architecture::amd_gpu_gfx702:
            case architecture::amd_gpu_gfx703:
            case architecture::amd_gpu_gfx704:
            case architecture::amd_gpu_gfx705:
            case architecture::amd_gpu_gfx801:
            case architecture::amd_gpu_gfx802:
            case architecture::amd_gpu_gfx803:
            case architecture::amd_gpu_gfx805:
            case architecture::amd_gpu_gfx810:
            case architecture::amd_gpu_gfx900:
            case architecture::amd_gpu_gfx902:
            case architecture::amd_gpu_gfx904:
            case architecture::amd_gpu_gfx906:
            case architecture::amd_gpu_gfx908:
            case architecture::amd_gpu_gfx909:
            case architecture::amd_gpu_gfx90a:
            case architecture::amd_gpu_gfx90c:
            case architecture::amd_gpu_gfx940:
            case architecture::amd_gpu_gfx941:
            case architecture::amd_gpu_gfx942:
            case architecture::amd_gpu_gfx1010:
            case architecture::amd_gpu_gfx1011:
            case architecture::amd_gpu_gfx1012:
            case architecture::amd_gpu_gfx1013:
            case architecture::amd_gpu_gfx1030:
            case architecture::amd_gpu_gfx1031:
            case architecture::amd_gpu_gfx1032:
            case architecture::amd_gpu_gfx1033:
            case architecture::amd_gpu_gfx1034:
            case architecture::amd_gpu_gfx1035:
            case architecture::amd_gpu_gfx1036:
            case architecture::amd_gpu_gfx1100:
            case architecture::amd_gpu_gfx1101:
            case architecture::amd_gpu_gfx1102:
            case architecture::amd_gpu_gfx1103:
            case architecture::amd_gpu_gfx1150:
            case architecture::amd_gpu_gfx1151:
            case architecture::amd_gpu_gfx1200:
            case architecture::amd_gpu_gfx1201: return found;
            case architecture::unknown: break;
        }
        return architecture::unknown;
    }
} // namespace SushiSYCL::Extension
