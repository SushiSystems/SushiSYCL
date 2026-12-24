/**************************************************************************/
/* graph_scratch.cpp                                                      */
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
 * @file graph_scratch.cpp
 * @brief Implements GraphScratch.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_scratch.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/usm/scratch_layout.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Is a kernel that borrows memory, and where its block is.
        struct Borrower
        {
                NodeIndex node;           /**< Names the kernel's node. */
                const KernelNode* kernel; /**< Is the kernel. */
                std::uint64_t offset;     /**< Counts the bytes before its block. */
        };

        /// @brief Returns the kernels of @p graph that borrow memory, and adds its size to @p size.
        std::vector<Borrower> borrowers_of(const Graph& graph, std::uint64_t& size)
        {
            std::vector<Borrower> borrowers;
            for (NodeIndex index = 0; const GraphNode& node : graph.nodes())
            {
                const auto* const kernel = std::get_if<KernelNode>(&node.command);
                if (kernel != nullptr && kernel->scratch.place != nullptr)
                {
                    borrowers.push_back({index, kernel, size});
                    size += scratch_size(kernel->scratch.counters, kernel->scratch.bytes);
                }
                ++index;
            }
            return borrowers;
        }

        /// @brief Returns the launch of @p kernel with an object that knows @p block.
        std::shared_ptr<const HeldLaunch> launch_with(const KernelNode& kernel,
                                                      const ScratchBlock& block)
        {
            auto launch = std::make_shared<HeldLaunch>(kernel.launch->launch());
            kernel.scratch.place(launch->argument(), block);
            return launch;
        }

        /// @brief Is where a kernel counts from 0.
        struct ClearedBlock
        {
                std::uint32_t* counters; /**< Points to the counters. */
                std::uint64_t count;     /**< Counts them. */
        };

        /// @brief Writes 0 into the counters of @p blocks and waits until @p stream has done so,
        /// whatever fails.
        Status clear_counters(Stream& stream, const std::vector<ClearedBlock>& blocks)
        {
            Status cleared = Status::Ok;
            for (const ClearedBlock& block : blocks)
            {
                if (block.count != 0 && cleared == Status::Ok)
                {
                    cleared = stream.set(block.counters, {0, sizeof(std::uint32_t)}, block.count);
                }
            }
            const Status ended = stream.synchronise();
            return cleared == Status::Ok ? ended : cleared;
        }
    } // namespace

    Result<GraphScratch> GraphScratch::lend_to(Graph& graph, Context& context, UsmHeap& heap)
    {
        std::uint64_t size = 0;
        const std::vector<Borrower> borrowers = borrowers_of(graph, size);
        if (borrowers.empty())
        {
            return GraphScratch(heap, nullptr);
        }
        const Result<void*> memory = heap.allocate(MemoryKind::Device, size, K_SCRATCH_ALIGNMENT);
        if (!memory)
        {
            return memory.status();
        }
        GraphScratch scratch(heap, memory.value());
        std::vector<ClearedBlock> blocks;
        for (const Borrower& borrower : borrowers)
        {
            const std::uint64_t counters = borrower.kernel->scratch.counters;
            const ScratchBlock block =
                scratch_block(static_cast<std::byte*>(memory.value()) + borrower.offset, counters);
            graph.replace_launch(borrower.node, launch_with(*borrower.kernel, block));
            blocks.push_back({block.counters, counters});
        }
        const Result<std::unique_ptr<Stream>> stream = context.create_stream();
        if (!stream)
        {
            return stream.status();
        }
        if (const Status cleared = clear_counters(*stream.value(), blocks); cleared != Status::Ok)
        {
            return cleared;
        }
        return scratch;
    }

    GraphScratch::GraphScratch(UsmHeap& heap, void* memory) noexcept : heap_(heap), memory_(memory)
    {
    }

    GraphScratch::GraphScratch(GraphScratch&& other) noexcept
        : heap_(other.heap_), memory_(std::exchange(other.memory_, nullptr))
    {
    }

    GraphScratch::~GraphScratch()
    {
        // The heap logs a failure, and nobody is left to return it to.
        static_cast<void>(heap_.release(memory_));
    }

    bool GraphScratch::is_empty() const noexcept
    {
        return memory_ == nullptr;
    }
} // namespace SushiSYCL::Runtime
