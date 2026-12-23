/**************************************************************************/
/* final_data.cpp                                                         */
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
 * @file final_data.cpp
 * @brief Calls the program's object that takes the data of a buffer.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/final_data.hpp>

#include <utility>

namespace SushiSYCL::Api
{
    FinalData::FinalData(const FinalDataCallbacks& callbacks) noexcept : callbacks_(callbacks)
    {
    }

    FinalData::~FinalData()
    {
        if (callbacks_.destroy != nullptr)
        {
            callbacks_.destroy(callbacks_.data);
        }
    }

    void FinalData::swap(FinalData& other) noexcept
    {
        std::swap(callbacks_, other.callbacks_);
    }

    void FinalData::enable(bool is_enabled) noexcept
    {
        is_enabled_ = is_enabled;
    }

    bool FinalData::is_wanted() const noexcept
    {
        return is_enabled_ && callbacks_.is_wanted != nullptr &&
               callbacks_.is_wanted(callbacks_.data);
    }

    void FinalData::write(const void* contents) const noexcept
    {
        callbacks_.write(callbacks_.data, contents);
    }
} // namespace SushiSYCL::Api
