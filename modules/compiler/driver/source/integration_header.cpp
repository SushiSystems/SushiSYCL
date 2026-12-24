/**************************************************************************/
/* integration_header.cpp                                                 */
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
 * @file integration_header.cpp
 * @brief Implements the text of the integration header.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/integration_header.hpp>

#include <SushiSYCL/device_image/image.hpp>

namespace SushiSYCL::Compiler
{
    std::string integration_header(std::string_view image_name)
    {
        std::string text = "#pragma clang system_header\n"
                           "#include <SushiSYCL/image_registration/image_registration.hpp>\n"
                           "#include <SushiSYCL/kernel_entry/source_anchor.hpp>\n"
                           "namespace\n"
                           "{\n"
                           "    alignas(";
        text += std::to_string(DeviceImage::K_IMAGE_ALIGNMENT);
        text += ") constexpr unsigned char sushisycl_device_image[] = {\n#embed \"";
        text += image_name;
        text += "\"\n"
                "    };\n"
                "    const SushiSYCL::ImageRegistration sushisycl_image_registration(\n"
                "        &SushiSYCL::K_SOURCE_ANCHOR, sushisycl_device_image,\n"
                "        sizeof(sushisycl_device_image));\n"
                "} // namespace\n";
        return text;
    }
} // namespace SushiSYCL::Compiler
