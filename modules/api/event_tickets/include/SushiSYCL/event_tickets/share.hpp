/**************************************************************************/
/* share.hpp                                                              */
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
 * @file share.hpp
 * @brief Declares a share of an object of the library that counts its shares.
 * @author Mustafa Garip
 * @see modules/api/event_tickets/README.md
 */

#pragma once

#include <utility>

namespace SushiSYCL::Api
{
    /**
     * @brief Keeps an object of the library alive, or holds none.
     *
     * @tparam Sharing Has the static functions `retain` and `release`, which take a share of a
     *         `Shared&` and give one back; neither throws.
     */
    template <typename Shared, typename Sharing>
    class Share final
    {
        public:
            /// @brief Holds no object.
            Share() noexcept = default;

            /// @brief Takes over the share the caller has in @p shared.
            explicit Share(Shared* shared) noexcept : shared_(shared)
            {
            }

            Share(const Share& other) noexcept : shared_(other.shared_)
            {
                if (shared_ != nullptr)
                {
                    Sharing::retain(*shared_);
                }
            }

            Share(Share&& other) noexcept : shared_(std::exchange(other.shared_, nullptr))
            {
            }

            Share& operator=(Share other) noexcept
            {
                std::swap(shared_, other.shared_);
                return *this;
            }

            ~Share()
            {
                if (shared_ != nullptr)
                {
                    Sharing::release(*shared_);
                }
            }

            /// @brief Returns the object, or null.
            [[nodiscard]] Shared* get() const noexcept
            {
                return shared_;
            }

            /// @brief Returns the object, or null, and leaves the share to the caller.
            [[nodiscard]] Shared* give_up() noexcept
            {
                return std::exchange(shared_, nullptr);
            }

            /// @brief Lets go of the object and returns where a function puts a share of another.
            [[nodiscard]] Shared*& receive() noexcept
            {
                *this = Share();
                return shared_;
            }

        private:
            Shared* shared_ = nullptr;
    };
} // namespace SushiSYCL::Api
