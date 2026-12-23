/**************************************************************************/
/* stack_switch_linux.cpp                                                 */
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
 * @file stack_switch_linux.cpp
 * @brief Defines the register switch for the calling conventions of x86-64 and AArch64.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#include "stack_switch.hpp"

#if defined(__linux__)

#include <cstdint>
#include <cstring>

/// @brief Is where the first switch to a stack arrives; it calls the function the frame names.
extern "C" void sushisycl_start_stack() noexcept;

#if defined(__x86_64__)

asm(R"(
    .text
    .p2align 4
    .globl sushisycl_switch_stack
    .hidden sushisycl_switch_stack
    .type sushisycl_switch_stack, @function
sushisycl_switch_stack:
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    subq $8, %rsp
    stmxcsr (%rsp)
    fnstcw 4(%rsp)
    movq %rsp, (%rdi)
    movq %rsi, %rsp
    ldmxcsr (%rsp)
    fldcw 4(%rsp)
    addq $8, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    ret
    .size sushisycl_switch_stack, . - sushisycl_switch_stack

    .p2align 4
    .globl sushisycl_start_stack
    .hidden sushisycl_start_stack
    .type sushisycl_start_stack, @function
sushisycl_start_stack:
    movq %r12, %rdi
    callq *%r13
    ud2
    .size sushisycl_start_stack, . - sushisycl_start_stack
)");

namespace SushiSYCL
{
    namespace
    {
        /// @brief Is what `sushisycl_switch_stack` leaves on a stack, the lowest address first.
        struct SwitchFrame
        {
                std::uint32_t vector_control = 0;      /**< Is the MXCSR register. */
                std::uint16_t x87_control = 0;         /**< Is the x87 control word. */
                std::uint64_t r15 = 0;                 /**< Is the register of that name. */
                std::uint64_t r14 = 0;                 /**< Is the register of that name. */
                void (*r13)(void*) noexcept = nullptr; /**< Is the function a new stack calls. */
                void* r12 = nullptr;                   /**< Is the argument of that function. */
                std::uint64_t rbx = 0;                 /**< Is the register of that name. */
                std::uint64_t rbp = 0;                 /**< Is the register of that name. */
                void (*return_address)() noexcept = nullptr; /**< Is where the switch arrives. */
        };
        static_assert(sizeof(SwitchFrame) == 64);

        /// @brief Returns the frame of a new stack, with the caller's floating-point modes.
        SwitchFrame first_frame(void (*start)(void*) noexcept, void* parameter) noexcept
        {
            SwitchFrame frame;
            asm volatile("stmxcsr %0" : "=m"(frame.vector_control));
            asm volatile("fnstcw %0" : "=m"(frame.x87_control));
            frame.r13 = start;
            frame.r12 = parameter;
            frame.return_address = &sushisycl_start_stack;
            return frame;
        }
    } // namespace
} // namespace SushiSYCL

#elif defined(__aarch64__)

asm(R"(
    .text
    .p2align 4
    .globl sushisycl_switch_stack
    .hidden sushisycl_switch_stack
    .type sushisycl_switch_stack, %function
sushisycl_switch_stack:
    sub sp, sp, #176
    stp x19, x20, [sp, #0]
    stp x21, x22, [sp, #16]
    stp x23, x24, [sp, #32]
    stp x25, x26, [sp, #48]
    stp x27, x28, [sp, #64]
    stp x29, x30, [sp, #80]
    stp d8, d9, [sp, #96]
    stp d10, d11, [sp, #112]
    stp d12, d13, [sp, #128]
    stp d14, d15, [sp, #144]
    mrs x10, fpcr
    str x10, [sp, #160]
    mov x9, sp
    str x9, [x0]
    mov sp, x1
    ldr x11, [sp, #160]
    cmp x10, x11
    b.eq 1f
    msr fpcr, x11
1:
    ldp x19, x20, [sp, #0]
    ldp x21, x22, [sp, #16]
    ldp x23, x24, [sp, #32]
    ldp x25, x26, [sp, #48]
    ldp x27, x28, [sp, #64]
    ldp x29, x30, [sp, #80]
    ldp d8, d9, [sp, #96]
    ldp d10, d11, [sp, #112]
    ldp d12, d13, [sp, #128]
    ldp d14, d15, [sp, #144]
    add sp, sp, #176
    ret
    .size sushisycl_switch_stack, . - sushisycl_switch_stack

    .p2align 4
    .globl sushisycl_start_stack
    .hidden sushisycl_start_stack
    .type sushisycl_start_stack, %function
sushisycl_start_stack:
    mov x0, x19
    blr x20
    brk #1
    .size sushisycl_start_stack, . - sushisycl_start_stack
)");

namespace SushiSYCL
{
    namespace
    {
        /// @brief Is what `sushisycl_switch_stack` leaves on a stack, the lowest address first.
        struct SwitchFrame
        {
                void* x19 = nullptr;                   /**< Is the argument of the function. */
                void (*x20)(void*) noexcept = nullptr; /**< Is the function a new stack calls. */
                std::uint64_t x21_to_x28[8] = {};      /**< Holds the registers of those names. */
                std::uint64_t x29 = 0;                 /**< Is the frame pointer. */
                void (*x30)() noexcept = nullptr;      /**< Is where the switch arrives. */
                std::uint64_t d8_to_d15[8] = {};       /**< Holds the registers of those names. */
                std::uint64_t fpcr = 0;                /**< Holds the floating-point modes. */
                std::uint64_t padding = 0;             /**< Keeps the stack aligned to 16 bytes. */
        };
        static_assert(sizeof(SwitchFrame) == 176);

        /// @brief Returns the frame of a new stack, with the caller's floating-point modes.
        SwitchFrame first_frame(void (*start)(void*) noexcept, void* parameter) noexcept
        {
            SwitchFrame frame;
            asm volatile("mrs %0, fpcr" : "=r"(frame.fpcr));
            frame.x19 = parameter;
            frame.x20 = start;
            frame.x30 = &sushisycl_start_stack;
            return frame;
        }
    } // namespace
} // namespace SushiSYCL

#else
#error "The register switch of a fiber is written for x86-64 and AArch64."
#endif

namespace SushiSYCL
{
    void* prepare_stack(std::byte* top, void (*start)(void* parameter) noexcept,
                        void* parameter) noexcept
    {
        const SwitchFrame frame = first_frame(start, parameter);
        std::byte* const place = top - sizeof(SwitchFrame);
        std::memcpy(place, &frame, sizeof(SwitchFrame));
        return place;
    }
} // namespace SushiSYCL

#endif
