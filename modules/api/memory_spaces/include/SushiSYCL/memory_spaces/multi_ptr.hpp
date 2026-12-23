/**************************************************************************/
/* multi_ptr.hpp                                                          */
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
 * @file multi_ptr.hpp
 * @brief Declares the pointer that says which memory it points to.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Gives a pointer to objects the operators of an iterator, and a pointer to `void` none.
     *
     * @tparam Derived The pointer, which inherits this class and has `get()`.
     */
    template <typename Derived, typename Element, typename = void>
    class PointerOperators
    {
    };

    /// @brief Is the case of objects.
    template <typename Derived, typename Element>
    class PointerOperators<Derived, Element, std::enable_if_t<!std::is_void_v<Element>>>
    {
        public:
            /// @brief Returns the object.
            [[nodiscard]] constexpr Element& operator*() const noexcept
            {
                return *address();
            }

            /// @brief Returns the pointer to the object.
            [[nodiscard]] constexpr Element* operator->() const noexcept
            {
                return address();
            }

            /// @brief Returns the object @p distance places on.
            [[nodiscard]] constexpr Element& operator[](std::ptrdiff_t distance) const noexcept
            {
                return address()[distance];
            }

            friend constexpr Derived& operator+=(Derived& pointer, std::ptrdiff_t distance) noexcept
            {
                return pointer = Derived(pointer.get() + distance);
            }

            friend constexpr Derived& operator-=(Derived& pointer, std::ptrdiff_t distance) noexcept
            {
                return pointer = Derived(pointer.get() - distance);
            }

            friend constexpr Derived& operator++(Derived& pointer) noexcept
            {
                return pointer += 1;
            }

            friend constexpr Derived& operator--(Derived& pointer) noexcept
            {
                return pointer -= 1;
            }

            friend constexpr Derived operator++(Derived& pointer, int) noexcept
            {
                const Derived before = pointer;
                ++pointer;
                return before;
            }

            friend constexpr Derived operator--(Derived& pointer, int) noexcept
            {
                const Derived before = pointer;
                --pointer;
                return before;
            }

            friend constexpr Derived operator+(const Derived& pointer,
                                               std::ptrdiff_t distance) noexcept
            {
                return Derived(pointer.get() + distance);
            }

            friend constexpr Derived operator-(const Derived& pointer,
                                               std::ptrdiff_t distance) noexcept
            {
                return Derived(pointer.get() - distance);
            }

            friend constexpr std::ptrdiff_t operator-(const Derived& left,
                                                      const Derived& right) noexcept
            {
                return left.get() - right.get();
            }

        private:
            /// @brief Returns the pointer's address.
            [[nodiscard]] constexpr Element* address() const noexcept
            {
                return static_cast<const Derived&>(*this).get();
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Points to an @p Element in the memory @p Space.
         *
         * @tparam Element Any type, or `void`.
         */
        template <typename Element, access::address_space Space, access::decorated IsDecorated>
        class multi_ptr
            : public SushiSYCL::Api::PointerOperators<multi_ptr<Element, Space, IsDecorated>,
                                                      Element>
        {
            public:
                static constexpr bool is_decorated = IsDecorated == access::decorated::yes;
                static constexpr access::address_space address_space = Space;

                using value_type = Element;
                using pointer = Element*;
                using reference = std::add_lvalue_reference_t<Element>;
                using iterator_category = std::random_access_iterator_tag;
                using difference_type = std::ptrdiff_t;

                /// @brief Points to nothing.
                constexpr multi_ptr() noexcept = default;

                /// @brief Points to nothing.
                constexpr multi_ptr(std::nullptr_t) noexcept
                {
                }

                /// @brief Points to what @p address points to.
                /// @pre That is in the memory @p Space.
                explicit constexpr multi_ptr(Element* address) noexcept : address_(address)
                {
                }

                /// @brief Points to what @p other points to, in the same memory or in any.
                template <typename Other, access::address_space OtherSpace,
                          access::decorated OtherIsDecorated,
                          std::enable_if_t<std::is_convertible_v<Other*, Element*> &&
                                               (OtherSpace == Space ||
                                                Space == access::address_space::generic_space),
                                           int> = 0>
                constexpr multi_ptr(
                    const multi_ptr<Other, OtherSpace, OtherIsDecorated>& other) noexcept
                    : address_(other.get())
                {
                }

                /// @brief Points to what @p other points to, which the caller knows to be in @p Space.
                template <typename Other, access::decorated OtherIsDecorated,
                          std::enable_if_t<std::is_convertible_v<Other*, Element*> &&
                                               Space != access::address_space::generic_space,
                                           int> = 0>
                explicit constexpr multi_ptr(
                    const multi_ptr<Other, access::address_space::generic_space, OtherIsDecorated>&
                        other) noexcept
                    : address_(other.get())
                {
                }

                /// @brief Is not there: two named memories have no address in common.
                template <typename Other, access::address_space OtherSpace,
                          access::decorated OtherIsDecorated,
                          std::enable_if_t<OtherSpace != Space &&
                                               OtherSpace != access::address_space::generic_space &&
                                               Space != access::address_space::generic_space,
                                           int> = 0>
                explicit multi_ptr(const multi_ptr<Other, OtherSpace, OtherIsDecorated>&) = delete;

                /// @brief Points to the object @p other points to, which the caller knows the type of.
                template <
                    typename Other, access::decorated OtherIsDecorated,
                    std::enable_if_t<std::is_void_v<Other> && !std::is_void_v<Element>, int> = 0>
                explicit constexpr multi_ptr(
                    const multi_ptr<Other, Space, OtherIsDecorated>& other) noexcept
                    : address_(static_cast<Element*>(other.get()))
                {
                }

                /// @brief Returns the address.
                [[nodiscard]] constexpr Element* get() const noexcept
                {
                    return address_;
                }

                /// @brief Returns the address.
                [[nodiscard]] constexpr Element* get_raw() const noexcept
                {
                    return address_;
                }

                /// @brief Returns the address.
                [[nodiscard]] constexpr Element* get_decorated() const noexcept
                {
                    return address_;
                }

                /// @brief Returns the address.
                constexpr operator Element*() const noexcept
                {
                    return address_;
                }

                friend constexpr bool operator==(const multi_ptr& left,
                                                 const multi_ptr& right) noexcept
                {
                    return left.address_ == right.address_;
                }

                friend constexpr bool operator!=(const multi_ptr& left,
                                                 const multi_ptr& right) noexcept
                {
                    return left.address_ != right.address_;
                }

                friend constexpr bool operator<(const multi_ptr& left,
                                                const multi_ptr& right) noexcept
                {
                    return left.address_ < right.address_;
                }

                friend constexpr bool operator>(const multi_ptr& left,
                                                const multi_ptr& right) noexcept
                {
                    return right < left;
                }

                friend constexpr bool operator<=(const multi_ptr& left,
                                                 const multi_ptr& right) noexcept
                {
                    return !(right < left);
                }

                friend constexpr bool operator>=(const multi_ptr& left,
                                                 const multi_ptr& right) noexcept
                {
                    return !(left < right);
                }

                friend constexpr bool operator==(const multi_ptr& left, std::nullptr_t) noexcept
                {
                    return left.address_ == nullptr;
                }

                friend constexpr bool operator==(std::nullptr_t, const multi_ptr& right) noexcept
                {
                    return right.address_ == nullptr;
                }

                friend constexpr bool operator!=(const multi_ptr& left, std::nullptr_t) noexcept
                {
                    return left.address_ != nullptr;
                }

                friend constexpr bool operator!=(std::nullptr_t, const multi_ptr& right) noexcept
                {
                    return right.address_ != nullptr;
                }

            private:
                Element* address_ = nullptr;
        };

        /// @brief Points to an @p Element in the memory of the device.
        template <typename Element, access::decorated IsDecorated = access::decorated::legacy>
        using global_ptr = multi_ptr<Element, access::address_space::global_space, IsDecorated>;

        /// @brief Points to an @p Element in the memory a work-group shares.
        template <typename Element, access::decorated IsDecorated = access::decorated::legacy>
        using local_ptr = multi_ptr<Element, access::address_space::local_space, IsDecorated>;

        /// @brief Points to an @p Element of the work-item.
        template <typename Element, access::decorated IsDecorated = access::decorated::legacy>
        using private_ptr = multi_ptr<Element, access::address_space::private_space, IsDecorated>;

        /// @brief Points to an @p Element in any memory.
        template <typename Element, access::decorated IsDecorated = access::decorated::legacy>
        using generic_ptr = multi_ptr<Element, access::address_space::generic_space, IsDecorated>;

        /// @brief Is a `global_ptr` without decoration.
        template <typename Element>
        using raw_global_ptr = global_ptr<Element, access::decorated::no>;

        /// @brief Is a `local_ptr` without decoration.
        template <typename Element>
        using raw_local_ptr = local_ptr<Element, access::decorated::no>;

        /// @brief Is a `private_ptr` without decoration.
        template <typename Element>
        using raw_private_ptr = private_ptr<Element, access::decorated::no>;

        /// @brief Is a `generic_ptr` without decoration.
        template <typename Element>
        using raw_generic_ptr = generic_ptr<Element, access::decorated::no>;

        /// @brief Is a `global_ptr` with decoration.
        template <typename Element>
        using decorated_global_ptr = global_ptr<Element, access::decorated::yes>;

        /// @brief Is a `local_ptr` with decoration.
        template <typename Element>
        using decorated_local_ptr = local_ptr<Element, access::decorated::yes>;

        /// @brief Is a `private_ptr` with decoration.
        template <typename Element>
        using decorated_private_ptr = private_ptr<Element, access::decorated::yes>;

        /// @brief Is a `generic_ptr` with decoration.
        template <typename Element>
        using decorated_generic_ptr = generic_ptr<Element, access::decorated::yes>;

        /// @brief Returns @p address as a pointer that says it points to the memory @p Space.
        /// @pre That is true.
        template <access::address_space Space, access::decorated IsDecorated, typename Element>
        [[nodiscard]] constexpr multi_ptr<Element, Space, IsDecorated>
        address_space_cast(Element* address) noexcept
        {
            return multi_ptr<Element, Space, IsDecorated>(address);
        }
    } // namespace sushisycl_v0
} // namespace sycl
