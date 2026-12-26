/**************************************************************************/
/* fake_backend.hpp                                                       */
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
 * @file fake_backend.hpp
 * @brief Defines a backend whose devices do nothing, and the source that hands it out.
 * @author Mustafa Garip
 * @see tests/runtime/runtime_root/README.md
 */

#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/plugin_loader/backend_source.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>

/// @brief Answers from a table and opens as it was told to.
class FakeDevice final : public SushiSYCL::Runtime::Device
{
    public:
        /// @brief Answers @p facts and refuses to open once for each of @p refusals.
        explicit FakeDevice(SushiSYCL::Runtime::DeviceFacts facts,
                            std::deque<SushiSYCL::Status> refusals = {})
            : facts_(std::move(facts)), refusals_(std::move(refusals))
        {
        }

        std::optional<SushiSYCL::Runtime::DeviceValue> query(std::string_view name) const override
        {
            return facts_.find(name);
        }

        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Context>> open_context() override
        {
            if (!refusals_.empty())
            {
                const SushiSYCL::Status refusal = refusals_.front();
                refusals_.pop_front();
                return refusal;
            }
            return std::unique_ptr<SushiSYCL::Runtime::Context>(
                std::make_unique<SushiSYCL::RecordingBackend::RecordingContext>());
        }

    private:
        SushiSYCL::Runtime::DeviceFacts facts_;
        std::deque<SushiSYCL::Status> refusals_;
};

/// @brief Returns the facts of a device of @p kind named @p name.
inline SushiSYCL::Runtime::DeviceFacts facts_of(SushiSYCL::Runtime::DeviceKind kind,
                                                std::string name)
{
    SushiSYCL::Runtime::DeviceFacts facts;
    facts.set(SushiSYCL::Runtime::K_DEVICE_KIND, kind)
        .set(SushiSYCL::Runtime::K_DEVICE_NAME, std::move(name));
    return facts;
}

/// @brief Hands over the platforms it was given.
class FakeBackend final : public SushiSYCL::Runtime::Backend
{
    public:
        /// @brief Answers to @p name, has no platform yet and counts its searches in @p searches.
        explicit FakeBackend(std::string name, int* searches = nullptr)
            : name_(std::move(name)), searches_(searches)
        {
        }

        /// @brief Adds the platform @p name with one device for each of @p devices.
        void add_platform(std::string name, std::vector<SushiSYCL::Runtime::DeviceFacts> devices)
        {
            SushiSYCL::Runtime::Platform platform;
            platform.name = std::move(name);
            for (SushiSYCL::Runtime::DeviceFacts& facts : devices)
            {
                platform.devices.push_back(std::make_unique<FakeDevice>(std::move(facts)));
            }
            platforms_.push_back(std::move(platform));
        }

        std::string_view name() const noexcept override
        {
            return name_;
        }

        std::uint32_t number() const noexcept override
        {
            return 1;
        }

        std::vector<SushiSYCL::Runtime::Platform> find_platforms() override
        {
            if (searches_ != nullptr)
            {
                ++*searches_;
            }
            return std::move(platforms_);
        }

    private:
        std::string name_;
        int* searches_;
        std::vector<SushiSYCL::Runtime::Platform> platforms_;
};

/// @brief Hands out the backends it was given and counts how often it is asked.
class FakeSource final : public SushiSYCL::Runtime::BackendSource
{
    public:
        /// @brief Adds one to @p loads at each call.
        explicit FakeSource(int& loads) : loads_(loads)
        {
        }

        /// @brief Adds @p backend behind the others.
        void add(std::unique_ptr<FakeBackend> backend)
        {
            backends_.emplace_back(std::move(backend));
        }

        std::vector<std::unique_ptr<SushiSYCL::Runtime::Backend>> load() override
        {
            ++loads_;
            return std::move(backends_);
        }

    private:
        int& loads_;
        std::vector<std::unique_ptr<SushiSYCL::Runtime::Backend>> backends_;
};
