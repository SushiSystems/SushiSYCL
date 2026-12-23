/**************************************************************************/
/* owed_point.hpp                                                         */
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
 * @file owed_point.hpp
 * @brief Declares the scope in which a thread is about to reach a point.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Says that the calling thread reaches a point after the scope, as a host task does.
     *
     * A wait in the scope for anything behind that point would wait for itself, so it returns
     * `Status::SelfWait` at once.
     */
    class OwedPoint final
    {
        public:
            /// @brief Opens the scope for the point @p mark names; the mark outlives it.
            explicit OwedPoint(const Mark& mark) noexcept;

            OwedPoint(const OwedPoint&) = delete;
            OwedPoint& operator=(const OwedPoint&) = delete;
            OwedPoint(OwedPoint&&) = delete;
            OwedPoint& operator=(OwedPoint&&) = delete;

            /// @brief Goes back to the scope around this one.
            ~OwedPoint();

        private:
            const MarkRecord* outer_;
    };
} // namespace SushiSYCL::Runtime
