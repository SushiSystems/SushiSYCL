/**************************************************************************/
/* compile_elem.cpp                                                       */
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
 * @file compile_elem.cpp
 * @brief Checks the places the names of elements stand for.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/elem.hpp>

namespace ElemChecks
{
    using sycl::elem;

    static_assert(elem::x == 0 && elem::y == 1 && elem::z == 2 && elem::w == 3);
    static_assert(elem::r == 0 && elem::g == 1 && elem::b == 2 && elem::a == 3);
    static_assert(elem::s0 == 0 && elem::s1 == 1 && elem::s2 == 2 && elem::s3 == 3);
    static_assert(elem::s4 == 4 && elem::s5 == 5 && elem::s6 == 6 && elem::s7 == 7);
    static_assert(elem::s8 == 8 && elem::s9 == 9 && elem::sA == 10 && elem::sB == 11);
    static_assert(elem::sC == 12 && elem::sD == 13 && elem::sE == 14 && elem::sF == 15);
} // namespace ElemChecks
