/**************************************************************************/
/* kernel_sources.hpp                                                     */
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
 * @file kernel_sources.hpp
 * @brief Holds kernels whose generated code tests read; ENTRY and ITEM stand for a target's words.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#pragma once

/// @brief Reads one of two fields of a struct, whichever a capture names, beside an array.
inline constexpr const char* K_FIELD_BY_CAPTURE = R"(
struct Square
{
    long long row = 0;
    long long column = 0;
    long long last = 0;
};

struct Flight
{
    Square held;
    float terms[4] = {};
};

struct Kernel
{
    bool by_row;
    long long order;
    long long reach;
    const float* source;
    float* sums;

    Square narrowed(Square square) const
    {
        const long long fixed = by_row ? square.column : square.row;
        const long long origin = by_row ? square.row : square.column;
        const long long end = by_row ? fixed + reach : (fixed < order ? fixed : origin);
        square.last = end - origin < square.last ? end - origin : square.last;
        return square;
    }

    [[gnu::always_inline]] void load(Flight& flight, const Square& square) const
    {
        const long long fixed = by_row ? square.column : square.row;
        const long long start = by_row ? square.row : square.column;
        for (int n = 0; n < 4; ++n)
        {
            flight.terms[n] = n < square.last ? source[fixed * order + start + n] : 0.0f;
        }
    }

    void operator()(int item) const
    {
        Flight flight;
        for (long long step = 0; step < item; ++step)
        {
            for (int n = 0; n < 4; ++n)
            {
                sums[n] += flight.terms[n];
            }
            flight.held = narrowed(Square{item, step, 4});
            load(flight, flight.held);
        }
    }
};

ENTRY void run(Kernel kernel)
{
    [[clang::always_inline]] kernel(ITEM);
}
)";

/// @brief Calls a member function of the kernel that grows to a thousand instructions.
inline constexpr const char* K_LONG_MEMBER = R"(
struct Kernel
{
    const float* source;
    float* packed;
    int width;
    int items;
    bool by_column;
    float scale;

    int row_of(int cell) const
    {
        return by_column ? cell % width : cell / width;
    }

    int column_of(int cell) const
    {
        return by_column ? cell / width : cell % width;
    }

    void stage(int item) const
    {
        for (int first = item; first < width * width; first += items * 16)
        {
            float values[16];
#pragma unroll
            for (int n = 0; n < 16; ++n)
            {
                const int cell = first + n * items;
                const int p = row_of(cell);
                const int q = column_of(cell);
                values[n] = cell < width * width && q <= p ? source[p * width + q] * scale : 0.0f;
            }
#pragma unroll
            for (int n = 0; n < 16; ++n)
            {
                const int cell = first + n * items;
                const int p = row_of(cell);
                const int q = column_of(cell);
                if (cell < width * width && q <= p)
                {
                    packed[p * (p + 1) / 2 + q] = values[n];
                }
            }
        }
    }

    void operator()(int item) const
    {
        stage(item);
        packed[item] += source[item];
    }
};

ENTRY void run(Kernel kernel)
{
    [[clang::always_inline]] kernel(ITEM);
}
)";

/// @brief Reads each value of a loop from one of two arrays, whichever a capture names.
inline constexpr const char* K_ADDRESS_BY_CAPTURE = R"(
struct Kernel
{
    bool is_held;
    const double* held;
    const double* stored;
    const double* row;
    double* sums;
    long long first;
    long long pitch;
    long long step;

    void operator()(int item) const
    {
        double sum = sums[item];
        for (long long t = 0; t < 1024; ++t)
        {
            const double solved =
                is_held ? held[(t - first) * pitch + item] : stored[t * step + item];
            sum -= row[t] * solved;
        }
        sums[item] = sum;
    }
};

ENTRY void run(Kernel kernel)
{
    [[clang::always_inline]] kernel(ITEM);
}
)";

/// @brief Multiplies two arrays, each with a stride of its own, over bounds read at run time.
inline constexpr const char* K_TWO_STRIDES = R"(
struct Kernel
{
    const float* left;
    float* right;
    long long left_stride;
    long long right_stride;
    long long first;
    long long last;

    void operator()(int item) const
    {
        float sum = 0;
        for (long long t = first; t < last; ++t)
        {
            sum += left[t * left_stride + item] * right[t * right_stride + item];
        }
        right[item] = sum;
    }
};

ENTRY void run(Kernel kernel)
{
    [[clang::always_inline]] kernel(ITEM);
}
)";

/// @brief Divides one number by another.
inline constexpr const char* K_DIVISION = R"(
ENTRY void run(float* quotient, float divisor)
{
    quotient[ITEM] /= divisor;
}
)";

/// @brief Adds up as many numbers as an argument says.
inline constexpr const char* K_SUM = R"(
ENTRY void run(const int* numbers, long long* sum, unsigned long long count)
{
    long long total = 0;
    for (unsigned long long i = 0; i < count; ++i)
    {
        total += numbers[i];
    }
    sum[ITEM] = total;
}
)";
