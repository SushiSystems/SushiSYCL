/**************************************************************************/
/* final_data.hpp                                                         */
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
 * @file final_data.hpp
 * @brief Holds where the data of a buffer goes at its end.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <SushiSYCL/buffer_requests/final_data_callbacks.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds the program's object that takes the data of a buffer; its buffer's lock guards
    /// it.
    class FinalData final
    {
        public:
            /// @brief Has nowhere to bring the data.
            FinalData() noexcept = default;

            /// @brief Takes over the object of @p callbacks, if any.
            explicit FinalData(const FinalDataCallbacks& callbacks) noexcept;

            FinalData(const FinalData&) = delete;
            FinalData& operator=(const FinalData&) = delete;
            FinalData(FinalData&&) = delete;
            FinalData& operator=(FinalData&&) = delete;

            /// @brief Destroys the object.
            ~FinalData();

            /// @brief Exchanges the objects of this one and @p other.
            void swap(FinalData& other) noexcept;

            /// @brief Says whether the data goes anywhere at all.
            void enable(bool is_enabled) noexcept;

            /// @brief Returns whether somebody still takes the data.
            [[nodiscard]] bool is_wanted() const noexcept;

            /// @brief Hands over the data, which @p contents points to.
            /// @pre is_wanted()
            void write(const void* contents) const noexcept;

        private:
            FinalDataCallbacks callbacks_;
            bool is_enabled_ = true;
    };
} // namespace SushiSYCL::Api
