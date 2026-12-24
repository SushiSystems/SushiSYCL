/**************************************************************************/
/* architecture.hpp                                                       */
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
 * @file architecture.hpp
 * @brief Declares the architectures of `sycl_ext_oneapi_device_architecture`.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/architectures/vendor_versions.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names the architecture of a device; within a family a newer one is larger.
            enum class architecture : std::uint64_t
            {
                unknown = 0, /**< Is none of the others. */
                x86_64 =
                    SushiSYCL::Extension::x86_version(), /**< Any CPU of the instruction set. */
                intel_cpu_spr = SushiSYCL::Extension::x86_version(1), /**< Sapphire Rapids. */
                intel_cpu_gnr = SushiSYCL::Extension::x86_version(2), /**< Granite Rapids. */
                intel_cpu_dmr = SushiSYCL::Extension::x86_version(3), /**< Diamond Rapids. */
                intel_gpu_bdw = SushiSYCL::Extension::intel_version(8, 0, 0), /**< Broadwell. */
                intel_gpu_skl = SushiSYCL::Extension::intel_version(9, 0, 9), /**< Skylake. */
                intel_gpu_kbl = SushiSYCL::Extension::intel_version(9, 1, 9), /**< Kaby Lake. */
                intel_gpu_cfl = SushiSYCL::Extension::intel_version(9, 2, 9), /**< Coffee Lake. */
                intel_gpu_apl = SushiSYCL::Extension::intel_version(9, 3, 0), /**< Apollo Lake. */
                intel_gpu_glk = SushiSYCL::Extension::intel_version(9, 4, 0), /**< Gemini Lake. */
                intel_gpu_whl = SushiSYCL::Extension::intel_version(9, 5, 0), /**< Whiskey Lake. */
                intel_gpu_aml = SushiSYCL::Extension::intel_version(9, 6, 0), /**< Amber Lake. */
                intel_gpu_cml = SushiSYCL::Extension::intel_version(9, 7, 0), /**< Comet Lake. */
                intel_gpu_icllp = SushiSYCL::Extension::intel_version(11, 0, 0), /**< Ice Lake. */
                intel_gpu_ehl = SushiSYCL::Extension::intel_version(11, 2, 0), /**< Elkhart Lake. */
                intel_gpu_tgllp = SushiSYCL::Extension::intel_version(12, 0, 0), /**< Tiger Lake. */
                intel_gpu_rkl = SushiSYCL::Extension::intel_version(12, 1, 0), /**< Rocket Lake. */
                intel_gpu_adl_s =
                    SushiSYCL::Extension::intel_version(12, 2, 0), /**< Alder Lake S. */
                intel_gpu_adl_p =
                    SushiSYCL::Extension::intel_version(12, 3, 0), /**< Alder Lake P. */
                intel_gpu_adl_n =
                    SushiSYCL::Extension::intel_version(12, 4, 0), /**< Alder Lake N. */
                intel_gpu_dg1 = SushiSYCL::Extension::intel_version(12, 10, 0), /**< DG1. */
                intel_gpu_acm_g10 =
                    SushiSYCL::Extension::intel_version(12, 55, 8), /**< Alchemist G10. */
                intel_gpu_acm_g11 =
                    SushiSYCL::Extension::intel_version(12, 56, 5), /**< Alchemist G11. */
                intel_gpu_acm_g12 =
                    SushiSYCL::Extension::intel_version(12, 57, 0), /**< Alchemist G12. */
                intel_gpu_pvc =
                    SushiSYCL::Extension::intel_version(12, 60, 7), /**< Ponte Vecchio. */
                intel_gpu_pvc_vg =
                    SushiSYCL::Extension::intel_version(12, 61, 7), /**< Ponte Vecchio VG. */
                intel_gpu_mtl_u =
                    SushiSYCL::Extension::intel_version(12, 70, 4), /**< Meteor Lake U. */
                intel_gpu_mtl_h =
                    SushiSYCL::Extension::intel_version(12, 71, 4), /**< Meteor Lake H. */
                intel_gpu_arl_h =
                    SushiSYCL::Extension::intel_version(12, 74, 4), /**< Arrow Lake H. */
                intel_gpu_bmg_g21 =
                    SushiSYCL::Extension::intel_version(20, 1, 4), /**< Battlemage G21. */
                intel_gpu_bmg_g31 =
                    SushiSYCL::Extension::intel_version(20, 2, 0), /**< Battlemage G31. */
                intel_gpu_lnl_m = SushiSYCL::Extension::intel_version(20, 4, 4), /**< Lunar Lake. */
                intel_gpu_ptl_h =
                    SushiSYCL::Extension::intel_version(30, 0, 4), /**< Panther Lake H. */
                intel_gpu_ptl_u =
                    SushiSYCL::Extension::intel_version(30, 1, 1), /**< Panther Lake U. */
                intel_gpu_wcl = SushiSYCL::Extension::intel_version(30, 3, 0), /**< Wildcat Lake. */
                intel_gpu_nvl_s =
                    SushiSYCL::Extension::intel_version(30, 4, 0), /**< Nova Lake S. */
                intel_gpu_nvl_u =
                    SushiSYCL::Extension::intel_version(30, 5, 0), /**< Nova Lake U. */
                intel_gpu_nvl_p =
                    SushiSYCL::Extension::intel_version(35, 10, 0), /**< Nova Lake P. */
                intel_gpu_cri =
                    SushiSYCL::Extension::intel_version(35, 11, 0), /**< Crescent Island. */
                nvidia_gpu_sm_50 =
                    SushiSYCL::Extension::nvidia_version(5, 0), /**< Compute capability 5.0. */
                nvidia_gpu_sm_52 =
                    SushiSYCL::Extension::nvidia_version(5, 2), /**< Compute capability 5.2. */
                nvidia_gpu_sm_53 =
                    SushiSYCL::Extension::nvidia_version(5, 3), /**< Compute capability 5.3. */
                nvidia_gpu_sm_60 =
                    SushiSYCL::Extension::nvidia_version(6, 0), /**< Compute capability 6.0. */
                nvidia_gpu_sm_61 =
                    SushiSYCL::Extension::nvidia_version(6, 1), /**< Compute capability 6.1. */
                nvidia_gpu_sm_62 =
                    SushiSYCL::Extension::nvidia_version(6, 2), /**< Compute capability 6.2. */
                nvidia_gpu_sm_70 =
                    SushiSYCL::Extension::nvidia_version(7, 0), /**< Compute capability 7.0. */
                nvidia_gpu_sm_72 =
                    SushiSYCL::Extension::nvidia_version(7, 2), /**< Compute capability 7.2. */
                nvidia_gpu_sm_75 =
                    SushiSYCL::Extension::nvidia_version(7, 5), /**< Compute capability 7.5. */
                nvidia_gpu_sm_80 =
                    SushiSYCL::Extension::nvidia_version(8, 0), /**< Compute capability 8.0. */
                nvidia_gpu_sm_86 =
                    SushiSYCL::Extension::nvidia_version(8, 6), /**< Compute capability 8.6. */
                nvidia_gpu_sm_87 =
                    SushiSYCL::Extension::nvidia_version(8, 7), /**< Compute capability 8.7. */
                nvidia_gpu_sm_89 =
                    SushiSYCL::Extension::nvidia_version(8, 9), /**< Compute capability 8.9. */
                nvidia_gpu_sm_90 =
                    SushiSYCL::Extension::nvidia_version(9, 0), /**< Compute capability 9.0. */
                nvidia_gpu_sm_90a =
                    SushiSYCL::Extension::nvidia_version(9, 0, 10), /**< Compute capability 9.0a. */
                amd_gpu_gfx700 = SushiSYCL::Extension::amd_version(7, 0, 0),   /**< `gfx700`. */
                amd_gpu_gfx701 = SushiSYCL::Extension::amd_version(7, 0, 1),   /**< `gfx701`. */
                amd_gpu_gfx702 = SushiSYCL::Extension::amd_version(7, 0, 2),   /**< `gfx702`. */
                amd_gpu_gfx703 = SushiSYCL::Extension::amd_version(7, 0, 3),   /**< `gfx703`. */
                amd_gpu_gfx704 = SushiSYCL::Extension::amd_version(7, 0, 4),   /**< `gfx704`. */
                amd_gpu_gfx705 = SushiSYCL::Extension::amd_version(7, 0, 5),   /**< `gfx705`. */
                amd_gpu_gfx801 = SushiSYCL::Extension::amd_version(8, 0, 1),   /**< `gfx801`. */
                amd_gpu_gfx802 = SushiSYCL::Extension::amd_version(8, 0, 2),   /**< `gfx802`. */
                amd_gpu_gfx803 = SushiSYCL::Extension::amd_version(8, 0, 3),   /**< `gfx803`. */
                amd_gpu_gfx805 = SushiSYCL::Extension::amd_version(8, 0, 5),   /**< `gfx805`. */
                amd_gpu_gfx810 = SushiSYCL::Extension::amd_version(8, 1, 0),   /**< `gfx810`. */
                amd_gpu_gfx900 = SushiSYCL::Extension::amd_version(9, 0, 0),   /**< `gfx900`. */
                amd_gpu_gfx902 = SushiSYCL::Extension::amd_version(9, 0, 2),   /**< `gfx902`. */
                amd_gpu_gfx904 = SushiSYCL::Extension::amd_version(9, 0, 4),   /**< `gfx904`. */
                amd_gpu_gfx906 = SushiSYCL::Extension::amd_version(9, 0, 6),   /**< `gfx906`. */
                amd_gpu_gfx908 = SushiSYCL::Extension::amd_version(9, 0, 8),   /**< `gfx908`. */
                amd_gpu_gfx909 = SushiSYCL::Extension::amd_version(9, 0, 9),   /**< `gfx909`. */
                amd_gpu_gfx90a = SushiSYCL::Extension::amd_version(9, 0, 10),  /**< `gfx90a`. */
                amd_gpu_gfx90c = SushiSYCL::Extension::amd_version(9, 0, 12),  /**< `gfx90c`. */
                amd_gpu_gfx940 = SushiSYCL::Extension::amd_version(9, 4, 0),   /**< `gfx940`. */
                amd_gpu_gfx941 = SushiSYCL::Extension::amd_version(9, 4, 1),   /**< `gfx941`. */
                amd_gpu_gfx942 = SushiSYCL::Extension::amd_version(9, 4, 2),   /**< `gfx942`. */
                amd_gpu_gfx1010 = SushiSYCL::Extension::amd_version(10, 1, 0), /**< `gfx1010`. */
                amd_gpu_gfx1011 = SushiSYCL::Extension::amd_version(10, 1, 1), /**< `gfx1011`. */
                amd_gpu_gfx1012 = SushiSYCL::Extension::amd_version(10, 1, 2), /**< `gfx1012`. */
                amd_gpu_gfx1013 = SushiSYCL::Extension::amd_version(10, 1, 3), /**< `gfx1013`. */
                amd_gpu_gfx1030 = SushiSYCL::Extension::amd_version(10, 3, 0), /**< `gfx1030`. */
                amd_gpu_gfx1031 = SushiSYCL::Extension::amd_version(10, 3, 1), /**< `gfx1031`. */
                amd_gpu_gfx1032 = SushiSYCL::Extension::amd_version(10, 3, 2), /**< `gfx1032`. */
                amd_gpu_gfx1033 = SushiSYCL::Extension::amd_version(10, 3, 3), /**< `gfx1033`. */
                amd_gpu_gfx1034 = SushiSYCL::Extension::amd_version(10, 3, 4), /**< `gfx1034`. */
                amd_gpu_gfx1035 = SushiSYCL::Extension::amd_version(10, 3, 5), /**< `gfx1035`. */
                amd_gpu_gfx1036 = SushiSYCL::Extension::amd_version(10, 3, 6), /**< `gfx1036`. */
                amd_gpu_gfx1100 = SushiSYCL::Extension::amd_version(11, 0, 0), /**< `gfx1100`. */
                amd_gpu_gfx1101 = SushiSYCL::Extension::amd_version(11, 0, 1), /**< `gfx1101`. */
                amd_gpu_gfx1102 = SushiSYCL::Extension::amd_version(11, 0, 2), /**< `gfx1102`. */
                amd_gpu_gfx1103 = SushiSYCL::Extension::amd_version(11, 0, 3), /**< `gfx1103`. */
                amd_gpu_gfx1150 = SushiSYCL::Extension::amd_version(11, 5, 0), /**< `gfx1150`. */
                amd_gpu_gfx1151 = SushiSYCL::Extension::amd_version(11, 5, 1), /**< `gfx1151`. */
                amd_gpu_gfx1200 = SushiSYCL::Extension::amd_version(12, 0, 0), /**< `gfx1200`. */
                amd_gpu_gfx1201 = SushiSYCL::Extension::amd_version(12, 0, 1), /**< `gfx1201`. */
                intel_gpu_bxt = intel_gpu_apl,                                 /**< Broxton. */
                intel_gpu_icl = intel_gpu_icllp,                               /**< Ice Lake. */
                intel_gpu_jsl = intel_gpu_ehl,                                 /**< Jasper Lake. */
                intel_gpu_tgl = intel_gpu_tgllp,                               /**< Tiger Lake. */
                intel_gpu_rpl_s = intel_gpu_adl_s,                             /**< Raptor Lake. */
                intel_gpu_dg2_g10 = intel_gpu_acm_g10, /**< Alchemist G10. */
                intel_gpu_dg2_g11 = intel_gpu_acm_g11, /**< Alchemist G11. */
                intel_gpu_dg2_g12 = intel_gpu_acm_g12, /**< Alchemist G12. */
                intel_gpu_mtl_s = intel_gpu_mtl_u,     /**< Meteor Lake S. */
                intel_gpu_arl_u = intel_gpu_mtl_u,     /**< Arrow Lake U. */
                intel_gpu_arl_s = intel_gpu_mtl_u,     /**< Arrow Lake S. */
                intel_gpu_nvl_hx = intel_gpu_nvl_s,    /**< Nova Lake HX. */
                intel_gpu_nvl_ul = intel_gpu_nvl_s,    /**< Nova Lake UL. */
                intel_gpu_nvl_h = intel_gpu_nvl_u,     /**< Nova Lake H. */
                intel_gpu_8_0_0 = intel_gpu_bdw,       /**< Version 8.0.0. */
                intel_gpu_9_0_9 = intel_gpu_skl,       /**< Version 9.0.9. */
                intel_gpu_9_1_9 = intel_gpu_kbl,       /**< Version 9.1.9. */
                intel_gpu_9_2_9 = intel_gpu_cfl,       /**< Version 9.2.9. */
                intel_gpu_9_3_0 = intel_gpu_apl,       /**< Version 9.3.0. */
                intel_gpu_9_4_0 = intel_gpu_glk,       /**< Version 9.4.0. */
                intel_gpu_9_5_0 = intel_gpu_whl,       /**< Version 9.5.0. */
                intel_gpu_9_6_0 = intel_gpu_aml,       /**< Version 9.6.0. */
                intel_gpu_9_7_0 = intel_gpu_cml,       /**< Version 9.7.0. */
                intel_gpu_11_0_0 = intel_gpu_icllp,    /**< Version 11.0.0. */
                intel_gpu_11_2_0 = intel_gpu_ehl,      /**< Version 11.2.0. */
                intel_gpu_12_0_0 = intel_gpu_tgllp,    /**< Version 12.0.0. */
                intel_gpu_12_1_0 = intel_gpu_rkl,      /**< Version 12.1.0. */
                intel_gpu_12_2_0 = intel_gpu_adl_s,    /**< Version 12.2.0. */
                intel_gpu_12_3_0 = intel_gpu_adl_p,    /**< Version 12.3.0. */
                intel_gpu_12_4_0 = intel_gpu_adl_n,    /**< Version 12.4.0. */
                intel_gpu_12_10_0 = intel_gpu_dg1,     /**< Version 12.10.0. */
                intel_gpu_12_55_8 = intel_gpu_acm_g10, /**< Version 12.55.8. */
                intel_gpu_12_56_5 = intel_gpu_acm_g11, /**< Version 12.56.5. */
                intel_gpu_12_57_0 = intel_gpu_acm_g12, /**< Version 12.57.0. */
                intel_gpu_12_60_7 = intel_gpu_pvc,     /**< Version 12.60.7. */
                intel_gpu_12_61_7 = intel_gpu_pvc_vg,  /**< Version 12.61.7. */
                intel_gpu_12_70_4 = intel_gpu_mtl_u,   /**< Version 12.70.4. */
                intel_gpu_12_71_4 = intel_gpu_mtl_h,   /**< Version 12.71.4. */
                intel_gpu_12_74_4 = intel_gpu_arl_h,   /**< Version 12.74.4. */
                intel_gpu_20_1_4 = intel_gpu_bmg_g21,  /**< Version 20.1.4. */
                intel_gpu_20_2_0 = intel_gpu_bmg_g31,  /**< Version 20.2.0. */
                intel_gpu_20_4_4 = intel_gpu_lnl_m,    /**< Version 20.4.4. */
                intel_gpu_30_0_4 = intel_gpu_ptl_h,    /**< Version 30.0.4. */
                intel_gpu_30_1_1 = intel_gpu_ptl_u,    /**< Version 30.1.1. */
                intel_gpu_30_3_0 = intel_gpu_wcl,      /**< Version 30.3.0. */
                intel_gpu_30_4_0 = intel_gpu_nvl_s,    /**< Version 30.4.0. */
                intel_gpu_30_5_0 = intel_gpu_nvl_u,    /**< Version 30.5.0. */
                intel_gpu_35_10_0 = intel_gpu_nvl_p,   /**< Version 35.10.0. */
                intel_gpu_35_11_0 = intel_gpu_cri,     /**< Version 35.11.0. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
