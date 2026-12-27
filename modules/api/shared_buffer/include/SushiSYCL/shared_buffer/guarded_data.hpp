/**************************************************************************/
/* guarded_data.hpp                                                       */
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
 * @file guarded_data.hpp
 * @brief Declares what a mutex of the program guards.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
    class EarlierUsers;

    /// @brief Is data that the program may use while it holds a mutex.
    class GuardedData
    {
        public:
            GuardedData() = default;
            GuardedData(const GuardedData&) = delete;
            GuardedData& operator=(const GuardedData&) = delete;
            GuardedData(GuardedData&&) = delete;
            GuardedData& operator=(GuardedData&&) = delete;
            virtual ~GuardedData() = default;

            /// @brief Adds everyone who may still use the data to @p users.
            virtual void list_users(EarlierUsers& users) = 0;

            /// @brief Brings the data into the memory of the program, which may change it there until
            /// the next use begins.
            /// @pre Everyone who used the data has ended, and no use begins before the return.
            virtual void hand_over() = 0;
    };
} // namespace SushiSYCL::Api
