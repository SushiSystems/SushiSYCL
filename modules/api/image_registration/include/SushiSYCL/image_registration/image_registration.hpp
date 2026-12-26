/**************************************************************************/
/* image_registration.hpp                                                 */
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
 * @file image_registration.hpp
 * @brief Declares the object that ties a source's device code to the binary it is part of.
 * @author Mustafa Garip
 * @see modules/api/image_registration/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL
{
    /**
     * @brief Holds the device image of one source while the binary of the source is loaded.
     *
     * `sushisycl++` defines one per source that has device code. The runtime reads the image where it
     * lies, and forgets it when the binary is unloaded.
     */
    class ImageRegistration final
    {
        public:
            /**
             * @brief Gives the runtime the @p size bytes at @p bytes, or nothing when there are none.
             *
             * @param source The address of the source's `K_SOURCE_ANCHOR`.
             */
            SUSHISYCL_API ImageRegistration(const void* source, const unsigned char* bytes,
                                            std::size_t size) noexcept;

            ImageRegistration(const ImageRegistration&) = delete;
            ImageRegistration& operator=(const ImageRegistration&) = delete;
            ImageRegistration(ImageRegistration&&) = delete;
            ImageRegistration& operator=(ImageRegistration&&) = delete;

            /// @brief Takes the image back.
            /// @pre No command that runs one of its kernels is still under way.
            SUSHISYCL_API ~ImageRegistration();

        private:
            const unsigned char* bytes_; /**< Is null when the runtime got nothing. */
    };
} // namespace SushiSYCL
