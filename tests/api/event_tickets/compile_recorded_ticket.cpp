/**************************************************************************/
/* compile_recorded_ticket.cpp                                            */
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
 * @file compile_recorded_ticket.cpp
 * @brief Checks the names of commands that a graph has.
 * @author Mustafa Garip
 * @see tests/api/event_tickets/README.md
 */

#include <SushiSYCL/event_tickets/recorded_ticket.hpp>

using namespace SushiSYCL::Api;

namespace
{
    constexpr std::uint32_t K_LARGEST_GRAPH = 0x7fffffff;
    constexpr EventTicket K_TICKET = recorded_ticket(5, 7);
} // namespace

static_assert(is_recorded(K_TICKET) && node_of(K_TICKET) == 7);
static_assert(is_recorded_in(K_TICKET, 5) && !is_recorded_in(K_TICKET, 4));
static_assert(!is_recorded(EventTicket{}), "A command of a queue is in no graph.");
static_assert(!is_recorded({1, 1, EventTicket::K_BESIDE_THE_LANES}));
static_assert(is_recorded_in(recorded_ticket(K_LARGEST_GRAPH, 0xffffffff), K_LARGEST_GRAPH) &&
                  node_of(recorded_ticket(K_LARGEST_GRAPH, 0xffffffff)) == 0xffffffff,
              "The largest numbers keep apart.");
