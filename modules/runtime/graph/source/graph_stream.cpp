/**************************************************************************/
/* graph_stream.cpp                                                       */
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
 * @file graph_stream.cpp
 * @brief Implements GraphStream.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_stream.hpp>

#include <memory>
#include <new>
#include <utility>

#include <SushiSYCL/submission/held_launch.hpp>

namespace SushiSYCL::Runtime
{
    GraphStream::GraphStream(Graph& graph, std::vector<NodeIndex> earlier) noexcept
        : graph_(graph), earlier_(std::move(earlier))
    {
    }

    void GraphStream::lend(ScratchLoan scratch) noexcept
    {
        scratch_ = std::move(scratch);
    }

    Result<NodeIndex> GraphStream::finish()
    {
        if (!last_)
        {
            const Status added = append(
                []
                {
                    return EmptyNode{};
                });
            if (added != Status::Ok)
            {
                return added;
            }
        }
        return *last_;
    }

    Status GraphStream::launch(const KernelLaunch& launch)
    {
        return append(
            [this, &launch]
            {
                return KernelNode{std::make_shared<const HeldLaunch>(launch),
                                  std::exchange(scratch_, {})};
            });
    }

    Status GraphStream::copy(void* destination, const void* source, std::size_t size)
    {
        return append(
            [&]
            {
                return CopyCommand{destination, source, size};
            });
    }

    Status GraphStream::copy_strided(const StridedCopy& copy)
    {
        return append(
            [&]
            {
                return HeldStridedCopy{copy};
            });
    }

    Status GraphStream::set(void* destination, SetPattern pattern, std::size_t count)
    {
        return append(
            [&]
            {
                return SetCommand{destination, pattern, count};
            });
    }

    Status GraphStream::wait_for(const Marker& /*marker*/)
    {
        return Status::Unsupported;
    }

    Status GraphStream::record(Marker& /*marker*/)
    {
        return Status::Unsupported;
    }

    Status GraphStream::synchronise()
    {
        return Status::Ok;
    }

    template <typename Create>
    Status GraphStream::append(const Create& create)
    {
        try
        {
            earlier_.reserve(1);
            last_ = graph_.add(create(), earlier_);
            earlier_.assign(1, *last_);
            return Status::Ok;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }
} // namespace SushiSYCL::Runtime
