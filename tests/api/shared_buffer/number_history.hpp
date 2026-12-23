/**************************************************************************/
/* number_history.hpp                                                     */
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
 * @file number_history.hpp
 * @brief Moves random numbers of a buffer between devices and the host.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/shared_buffer/command_accesses.hpp>
#include <SushiSYCL/shared_buffer/host_access.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

/**
 * @brief Copies random numbers inside its part of a buffer on random devices, and reads and writes
 *        some on the host, beside a list that says what each number has to be.
 */
class NumberHistory final
{
    public:
        using Number = std::uint32_t;

        /// @brief Has the numbers of @p buffer from @p first on, which are now those of @p expected.
        NumberHistory(SushiSYCL::Api::SharedBuffer& buffer, std::size_t first,
                      std::vector<Number> expected, unsigned int seed)
            : buffer_(buffer), first_(first), expected_(std::move(expected)), random_(seed)
        {
        }

        /// @brief Takes @p count steps on @p queues.
        void run(int count, const std::vector<SushiSYCL::Api::SharedQueue*>& queues)
        {
            for (int step = 0; step < count; ++step)
            {
                if (pick(4) == 0)
                {
                    use_on_host();
                }
                else
                {
                    copy_on(*queues[pick(queues.size())]);
                }
            }
        }

        /// @brief Returns what the numbers have to be.
        const std::vector<Number>& expected() const noexcept
        {
            return expected_;
        }

        /// @brief Returns how many numbers the host has read wrong and how many calls have failed.
        int mistakes() const noexcept
        {
            return mistakes_;
        }

    private:
        /// @brief Returns a random number below @p end.
        std::size_t pick(std::size_t end)
        {
            return std::uniform_int_distribution<std::size_t>(0, end - 1)(random_);
        }

        /// @brief Returns the access to @p count numbers from @p begin on.
        SushiSYCL::Api::BufferAccess access_to(std::size_t begin, std::size_t count,
                                               bool needs_data, bool writes) const
        {
            return {&buffer_,
                    (first_ + begin) * sizeof(Number),
                    count * sizeof(Number),
                    false,
                    needs_data,
                    writes};
        }

        /// @brief Copies some numbers over others with a command of @p queue.
        void copy_on(SushiSYCL::Api::SharedQueue& queue)
        {
            const std::size_t half = expected_.size() / 2;
            const std::size_t count = 1 + pick(half);
            const std::size_t low = pick(half - count + 1);
            const std::size_t high = half + pick(half - count + 1);
            const bool goes_up = pick(2) == 0;
            const std::size_t from = goes_up ? low : high;
            const std::size_t to = goes_up ? high : low;
            const std::vector<SushiSYCL::Api::BufferAccess> accesses{
                access_to(from, count, true, false), access_to(to, count, false, true)};
            const auto placed = buffer_.place(&queue.device());
            auto* const numbers = static_cast<Number*>(placed ? placed.value() : nullptr) + first_;
            const auto begun = SushiSYCL::Api::CommandAccesses::begin(queue, accesses, {});
            SushiSYCL::Api::EventTicket ticket;
            const SushiSYCL::Status given =
                queue.issue(SushiSYCL::Runtime::CopyCommand{numbers + to, numbers + from,
                                                            count * sizeof(Number)},
                            begun.value()->dependencies(), ticket);
            begun.value()->enter(ticket);
            mistakes_ += given == SushiSYCL::Status::Ok ? 0 : 1;
            std::copy_n(expected_.begin() + static_cast<std::ptrdiff_t>(from), count,
                        expected_.begin() + static_cast<std::ptrdiff_t>(to));
        }

        /// @brief Compares some numbers on the host and writes new ones in every second case.
        void use_on_host()
        {
            const std::size_t begin = pick(expected_.size());
            const std::size_t count = 1 + pick(expected_.size() - begin);
            const bool writes = pick(2) == 0;
            void* address = nullptr;
            const auto held =
                SushiSYCL::Api::HostAccess::begin(access_to(begin, count, true, writes), address);
            mistakes_ += held ? 0 : 1;
            auto* const numbers = static_cast<Number*>(address) + first_;
            for (std::size_t place = begin; place < begin + count; ++place)
            {
                mistakes_ += numbers[place] == expected_[place] ? 0 : 1;
                if (writes)
                {
                    expected_[place] = static_cast<Number>(random_());
                    numbers[place] = expected_[place];
                }
            }
        }

        SushiSYCL::Api::SharedBuffer& buffer_;
        std::size_t first_;
        std::vector<Number> expected_;
        std::mt19937 random_;
        int mistakes_ = 0;
};
