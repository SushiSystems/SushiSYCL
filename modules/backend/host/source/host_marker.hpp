/**************************************************************************/
/* host_marker.hpp                                                        */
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
 * @file host_marker.hpp
 * @brief Declares a point in the order of a host stream.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <memory>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/own_object.hpp>

#include "stream_progress.hpp"

namespace SushiSYCL::HostBackend
{
    /// @brief Holds the time at which a marker was reached.
    using MarkerTime = std::chrono::steady_clock::time_point;

    /// @brief Names a stream and the count of its commands before the point.
    class HostMarker final : public Runtime::OwnObject<HostMarker, Runtime::Marker>
    {
        public:
            /// @brief Creates a marker nobody has recorded.
            explicit HostMarker(Runtime::MarkerTiming timing);

            [[nodiscard]] Result<bool> is_reached() const override;
            Status wait() const override;
            [[nodiscard]] Result<std::chrono::nanoseconds>
            elapsed_since(const Runtime::Marker& earlier) const override;
            [[nodiscard]] Result<std::chrono::steady_clock::time_point> reached_at() const override;

            /// @brief Returns a new place for a stream to write the time to, or null for an untimed
            /// marker.
            [[nodiscard]] std::shared_ptr<MarkerTime> create_time() const;

            /// @brief Moves the marker behind the first @p count commands of the stream of
            /// @p progress, which writes the time to @p time.
            void move_to(std::shared_ptr<StreamProgress> progress, std::uint64_t count,
                         std::shared_ptr<MarkerTime> time) noexcept;

            /// @brief Returns the progress of the stream, or null when nobody recorded the marker.
            [[nodiscard]] const std::shared_ptr<StreamProgress>& progress() const noexcept;

            /// @brief Returns the count of the stream's commands before the point.
            [[nodiscard]] std::uint64_t count() const noexcept;

        private:
            std::shared_ptr<StreamProgress> progress_;
            std::uint64_t count_ = 0;
            Runtime::MarkerTiming timing_;
            std::shared_ptr<MarkerTime> time_;
    };
} // namespace SushiSYCL::HostBackend
