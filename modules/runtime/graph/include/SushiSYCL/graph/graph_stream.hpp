/**************************************************************************/
/* graph_stream.hpp                                                       */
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
 * @file graph_stream.hpp
 * @brief Declares GraphStream, the stream that writes its commands into a graph.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/submission/command.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Adds the commands it gets to a graph, one behind the other, and runs none.
     *
     * It stands for one submission, whose commands wait for the nodes the stream was made with. A
     * marker has no place in a graph, so a command that needs one is refused.
     */
    class GraphStream final : public OwnObject<GraphStream, Stream>
    {
        public:
            /// @brief Adds to @p graph, which outlives the stream, behind the nodes @p earlier.
            GraphStream(Graph& graph, std::vector<NodeIndex> earlier) noexcept;

            /// @brief Adds @p command, as a queue gives one to its stream.
            template <Command Issued>
            Status issue(const Issued& command)
            {
                return command.run(*this);
            }

            /// @brief Notes that the next kernel borrows @p scratch.
            void lend(ScratchLoan scratch) noexcept;

            /// @brief Returns the last node of the submission, an empty one if it has no command.
            [[nodiscard]] Result<NodeIndex> finish();

            Status launch(const KernelLaunch& launch) override;
            Status copy(void* destination, const void* source, std::size_t size) override;
            Status copy_strided(const StridedCopy& copy) override;
            Status set(void* destination, SetPattern pattern, std::size_t count) override;
            Status wait_for(const Marker& marker) override;
            Status record(Marker& marker) override;
            Status synchronise() override;

        private:
            /// @brief Adds the node that @p create returns the command of.
            template <typename Create>
            Status append(const Create& create);

            Graph& graph_;
            std::vector<NodeIndex> earlier_;
            std::optional<NodeIndex> last_;
            ScratchLoan scratch_;
    };
} // namespace SushiSYCL::Runtime
