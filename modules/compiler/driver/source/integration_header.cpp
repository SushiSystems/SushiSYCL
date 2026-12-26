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

#include <cstdint>

#include <SushiSYCL/device_image/image.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns @p path as it stands between the quotes of an assembler's directive.
        std::string assembler_text(std::string_view path)
        {
            std::string text;
            for (const char character : path)
            {
                if (character == '\\' || character == '"')
                {
                    text += '\\';
                }
                text += character;
            }
            return text;
        }

        /// @brief The bytes before an image in its section, of which the first eight are its size.
        constexpr std::size_t K_SECTION_HEAD = DeviceImage::K_IMAGE_ALIGNMENT;

        /// @brief Returns the header that registers the image @p definition defines, whose first
        /// byte and size are the expressions @p bytes and @p size.
        std::string registering_header(std::string_view definition, std::string_view bytes,
                                       std::string_view size)
        {
            std::string text = "#pragma clang system_header\n"
                               "#include <SushiSYCL/image_registration/image_registration.hpp>\n"
                               "#include <SushiSYCL/kernel_entry/source_anchor.hpp>\n";
            text += definition;
            text += "namespace\n"
                    "{\n"
                    "    const SushiSYCL::ImageRegistration sushisycl_image_registration(\n"
                    "        &SushiSYCL::K_SOURCE_ANCHOR, ";
            text += bytes;
            text += ", ";
            text += size;
            text += ");\n"
                    "} // namespace\n";
            return text;
        }
    } // namespace

    std::string reserved_image_header()
    {
        const std::string section(K_IMAGE_SECTION);
        const std::string alignment = std::to_string(DeviceImage::K_IMAGE_ALIGNMENT);
        const std::string definition =
            "#if defined(_WIN32)\n"
            "__asm__(\".section " +
            section +
            ",\\\"dr\\\"\");\n"
            "#else\n"
            "__asm__(\".section " +
            section +
            ",\\\"a\\\",@progbits\");\n"
            "#endif\n"
            "__asm__(R\"sushisycl(\n"
            ".balign " +
            alignment + "\nsushisycl_device_image:\n.zero " + std::to_string(K_SECTION_HEAD) +
            "\n.text\n)sushisycl\");\n"
            "extern \"C\" __attribute__((visibility(\"hidden\")))\n"
            "const unsigned long long sushisycl_device_image[]\n"
            "    __asm__(\"sushisycl_device_image\");\n";
        return registering_header(
            definition,
            "reinterpret_cast<const unsigned char*>(sushisycl_device_image) + " +
                std::to_string(K_SECTION_HEAD),
            "sushisycl_device_image[0]");
    }

    std::string image_section(std::string_view image)
    {
        constexpr unsigned int K_BITS_PER_BYTE = 8;
        std::string contents(K_SECTION_HEAD, '\0');
        contents.reserve(contents.size() + image.size());
        for (std::size_t byte = 0; byte < sizeof(std::uint64_t); ++byte)
        {
            contents[byte] =
                static_cast<char>(std::uint64_t{image.size()} >> (byte * K_BITS_PER_BYTE));
        }
        contents += image;
        return contents;
    }

    std::string assembled_image_header(std::string_view image_path, std::size_t image_size)
    {
        // The label has no `.globl`, so each object has an image of its own under the one name.
        std::string definition = "#if defined(_WIN32)\n"
                                 "__asm__(\".section .rdata,\\\"dr\\\"\");\n"
                                 "#else\n"
                                 "__asm__(\".section .rodata,\\\"a\\\"\");\n"
                                 "#endif\n"
                                 "__asm__(R\"sushisycl(\n"
                                 ".balign ";
        definition += std::to_string(DeviceImage::K_IMAGE_ALIGNMENT);
        definition += "\nsushisycl_device_image:\n.incbin \"";
        definition += assembler_text(image_path);
        definition += "\"\n.text\n)sushisycl\");\n"
                      "extern \"C\" __attribute__((visibility(\"hidden\")))\n"
                      "const unsigned char sushisycl_device_image[]\n"
                      "    __asm__(\"sushisycl_device_image\");\n";
        return registering_header(definition, "sushisycl_device_image",
                                  std::to_string(image_size));
    }

    std::string embedded_image_header(std::string_view image_name)
    {
        std::string definition = "namespace\n"
                                 "{\n"
                                 "    alignas(";
        definition += std::to_string(DeviceImage::K_IMAGE_ALIGNMENT);
        definition += ") constexpr unsigned char sushisycl_device_image[] = {\n#embed \"";
        definition += image_name;
        definition += "\"\n"
                      "    };\n"
                      "} // namespace\n";
        return registering_header(definition, "sushisycl_device_image",
                                  "sizeof(sushisycl_device_image)");
    }
} // namespace SushiSYCL::Compiler
