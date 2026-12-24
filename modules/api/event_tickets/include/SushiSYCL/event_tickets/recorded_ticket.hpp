/**************************************************************************/
/* recorded_ticket.hpp                                                    */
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
 * @file recorded_ticket.hpp
 * @brief Names the commands a graph has in place of a device.
 * @author Mustafa Garip
 * @see modules/api/event_tickets/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/event_tickets/event_reference.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the bits of a ticket that number the node; those above number the graph.
    inline constexpr std::uint32_t K_NODE_BITS = 32;

    /// @brief Sets the names of recorded commands apart from the numbers of a queue's own.
    inline constexpr std::uint64_t K_RECORDED_BIT = std::uint64_t{1} << 63;

    /// @brief Returns the name of the node @p node of the graph @p graph, whose highest bit is not
    /// part of the name.
    [[nodiscard]] constexpr EventTicket recorded_ticket(std::uint32_t graph,
                                                        std::uint32_t node) noexcept
    {
        const std::uint64_t name = std::uint64_t{graph} << K_NODE_BITS | node;
        return {K_RECORDED_BIT | name, 0, EventTicket::K_IN_A_GRAPH};
    }

    /// @brief Returns whether @p ticket names a command of a graph.
    [[nodiscard]] constexpr bool is_recorded(const EventTicket& ticket) noexcept
    {
        return ticket.lane == EventTicket::K_IN_A_GRAPH;
    }

    /// @brief Returns whether @p ticket names a node of the graph @p graph.
    [[nodiscard]] constexpr bool is_recorded_in(const EventTicket& ticket,
                                                std::uint32_t graph) noexcept
    {
        const std::uint64_t first = K_RECORDED_BIT | std::uint64_t{graph} << K_NODE_BITS;
        return is_recorded(ticket) && ticket.submission >> K_NODE_BITS == first >> K_NODE_BITS;
    }

    /// @brief Returns the number of the node that @p ticket names.
    /// @pre is_recorded(ticket)
    [[nodiscard]] constexpr std::uint32_t node_of(const EventTicket& ticket) noexcept
    {
        return static_cast<std::uint32_t>(ticket.submission);
    }
} // namespace SushiSYCL::Api
