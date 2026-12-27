/**************************************************************************/
/* buffer.hpp                                                             */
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
 * @file buffer.hpp
 * @brief Defines the data that commands name through accessors.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/access_modes/accessor_declarations.hpp>
#include <SushiSYCL/buffers/buffer_allocator.hpp>
#include <SushiSYCL/buffers/buffer_part.hpp>
#include <SushiSYCL/buffers/buffer_plan.hpp>
#include <SushiSYCL/buffers/buffer_properties.hpp>
#include <SushiSYCL/buffers/data_destination.hpp>
#include <SushiSYCL/buffers/shared_buffer_access.hpp>
#include <SushiSYCL/device_copyable/is_device_copyable.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/index_space/contiguous_block.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    struct BufferParts;

    /// @brief Is true for a type whose elements lie side by side behind a pointer to @p Element.
    template <typename Candidate, typename Element, typename = void>
    inline constexpr bool is_contiguous_container_v = false;

    /// @brief Is the case of such a type.
    template <typename Candidate, typename Element>
    inline constexpr bool
        is_contiguous_container_v<Candidate, Element,
                                  std::void_t<decltype(std::data(std::declval<Candidate&>())),
                                              decltype(std::size(std::declval<Candidate&>()))>> =
            std::is_convertible_v<decltype(std::data(std::declval<Candidate&>())), const Element*>;

    /// @brief Is true for a type that is an iterator.
    template <typename Candidate, typename = void>
    inline constexpr bool is_iterator_v = false;

    /// @brief Is the case of such a type.
    template <typename Candidate>
    inline constexpr bool is_iterator_v<
        Candidate, std::void_t<typename std::iterator_traits<Candidate>::iterator_category>> = true;

    /// @brief Throws `errc::invalid` with @p message unless @p holds.
    inline void require_of_buffer(bool holds, const char* message)
    {
        if (!holds)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid), message);
        }
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Owns data that commands and the host name through accessors.
         *
         * The last copy ends the buffer, which waits when the data goes back to the program.
         * @tparam T A type whose bytes can be copied.
         * @tparam Dimensions 1, 2 or 3.
         * @tparam AllocatorT Allocates the host's copy where the program gives none.
         */
        template <typename T, int Dimensions = 1,
                  typename AllocatorT = buffer_allocator<std::remove_const_t<T>>>
        class buffer
        {
                static_assert(is_device_copyable_v<T>,
                              "A buffer moves its elements by copying their bytes.");

                using Plan = SushiSYCL::Api::BufferPlan<T, AllocatorT>;
                using Value = std::remove_const_t<T>;

            public:
                using value_type = T;
                using reference = value_type&;
                using const_reference = const value_type&;
                using allocator_type = AllocatorT;

                /// @brief Holds @p extent elements with no value yet.
                buffer(const range<Dimensions>& extent, AllocatorT allocator,
                       const property_list& properties = {})
                    : part_(Plan(extent.size(), allocator, properties).make()),
                      extent_(extent),
                      allocator_(allocator)
                {
                }

                /// @brief Holds @p extent elements with no value yet.
                buffer(const range<Dimensions>& extent, const property_list& properties = {})
                    : buffer(extent, AllocatorT(), properties)
                {
                }

                /**
                 * @brief Holds the @p extent elements from @p data on, whose memory it uses until its
                 *        end.
                 *
                 * The end waits for the commands, and leaves the data there unless the elements are
                 * `const`.
                 */
                template <
                    typename Host,
                    std::enable_if_t<std::is_same_v<std::remove_const_t<Host>, Value>, int> = 0>
                buffer(Host* data, const range<Dimensions>& extent, AllocatorT allocator,
                       const property_list& properties = {})
                    : part_(Plan(extent.size(), allocator, properties).make_over(data)),
                      extent_(extent),
                      allocator_(allocator)
                {
                }

                /// @brief Holds the elements from @p data on, as above.
                template <
                    typename Host,
                    std::enable_if_t<std::is_same_v<std::remove_const_t<Host>, Value>, int> = 0>
                buffer(Host* data, const range<Dimensions>& extent,
                       const property_list& properties = {})
                    : buffer(data, extent, AllocatorT(), properties)
                {
                }

                /// @brief Holds the elements of @p container, as those behind a pointer.
                template <
                    typename Container,
                    std::enable_if_t<Dimensions == 1 &&
                                         SushiSYCL::Api::is_contiguous_container_v<Container, T>,
                                     int> = 0>
                buffer(Container& container, AllocatorT allocator,
                       const property_list& properties = {})
                    : buffer(std::data(container), range<Dimensions>(std::size(container)),
                             allocator, properties)
                {
                }

                /// @brief Holds the elements of @p container, as those behind a pointer.
                template <
                    typename Container,
                    std::enable_if_t<Dimensions == 1 &&
                                         SushiSYCL::Api::is_contiguous_container_v<Container, T>,
                                     int> = 0>
                buffer(Container& container, const property_list& properties = {})
                    : buffer(container, AllocatorT(), properties)
                {
                }

                /// @brief Holds the @p extent elements @p data points to and shares their memory; the
                /// data stays there when the program shares it too at the end.
                buffer(const std::shared_ptr<T>& data, const range<Dimensions>& extent,
                       AllocatorT allocator, const property_list& properties = {})
                    : part_(Plan(extent.size(), allocator, properties).make_over(data)),
                      extent_(extent),
                      allocator_(allocator)
                {
                }

                /// @brief Holds the elements @p data points to, as above.
                buffer(const std::shared_ptr<T>& data, const range<Dimensions>& extent,
                       const property_list& properties = {})
                    : buffer(data, extent, AllocatorT(), properties)
                {
                }

                /// @brief Holds the elements @p data points to, as above.
                buffer(const std::shared_ptr<T[]>& data, const range<Dimensions>& extent,
                       AllocatorT allocator, const property_list& properties = {})
                    : part_(Plan(extent.size(), allocator, properties).make_over(data)),
                      extent_(extent),
                      allocator_(allocator)
                {
                }

                /// @brief Holds the elements @p data points to, as above.
                buffer(const std::shared_ptr<T[]>& data, const range<Dimensions>& extent,
                       const property_list& properties = {})
                    : buffer(data, extent, AllocatorT(), properties)
                {
                }

                /// @brief Holds a copy of the elements from @p first to @p last.
                template <
                    typename InputIterator,
                    std::enable_if_t<
                        Dimensions == 1 && SushiSYCL::Api::is_iterator_v<InputIterator>, int> = 0>
                buffer(InputIterator first, InputIterator last, AllocatorT allocator,
                       const property_list& properties = {})
                    : buffer(copy_of(first, last, allocator, properties), allocator)
                {
                }

                /// @brief Holds a copy of the elements from @p first to @p last.
                template <
                    typename InputIterator,
                    std::enable_if_t<
                        Dimensions == 1 && SushiSYCL::Api::is_iterator_v<InputIterator>, int> = 0>
                buffer(InputIterator first, InputIterator last,
                       const property_list& properties = {})
                    : buffer(first, last, AllocatorT(), properties)
                {
                }

                /**
                 * @brief Stands for the @p extent elements of @p whole from @p first on, which lie
                 *        side by side.
                 *
                 * Commands that use other elements of @p whole need not wait for each other.
                 * @throws exception with `errc::invalid` when @p whole is a part itself, or has no
                 *         such elements, or they do not lie side by side.
                 */
                buffer(buffer& whole, const id<Dimensions>& first, const range<Dimensions>& extent)
                    : part_(part_of(whole, first, extent)),
                      extent_(extent),
                      allocator_(whole.allocator_)
                {
                }

                /// @brief Returns how many elements each dimension has.
                [[nodiscard]] range<Dimensions> get_range() const noexcept
                {
                    return extent_;
                }

                /// @brief Returns how many bytes the elements have.
                [[nodiscard]] std::size_t byte_size() const noexcept
                {
                    return part_->size();
                }

                /// @brief Returns how many elements there are.
                [[nodiscard]] std::size_t size() const noexcept
                {
                    return extent_.size();
                }

                /// @brief Returns the allocator of the host's copy.
                [[nodiscard]] AllocatorT get_allocator() const
                {
                    return allocator_;
                }

                /// @brief Returns an accessor for the command of @p group.
                template <access_mode Mode = access_mode::read_write,
                          target Target = target::device>
                [[nodiscard]] accessor<T, Dimensions, Mode, Target> get_access(handler& group)
                {
                    return accessor<T, Dimensions, Mode, Target>(*this, group);
                }

                /// @brief Returns an accessor to @p extent elements from @p first on for the command
                /// of @p group.
                template <access_mode Mode = access_mode::read_write,
                          target Target = target::device>
                [[nodiscard]] accessor<T, Dimensions, Mode, Target>
                get_access(handler& group, range<Dimensions> extent, id<Dimensions> first = {})
                {
                    return accessor<T, Dimensions, Mode, Target>(*this, group, extent, first);
                }

                /// @brief Returns `accessor{*this, arguments...}`.
                template <
                    typename... Arguments,
                    std::enable_if_t<
                        !(std::is_integral_v<std::remove_reference_t<Arguments>> || ...), int> = 0>
                [[nodiscard]] auto get_access(Arguments&&... arguments)
                {
                    return accessor{*this, std::forward<Arguments>(arguments)...};
                }

                /// @brief Returns `host_accessor{*this, arguments...}`.
                template <typename... Arguments>
                [[nodiscard]] auto get_host_access(Arguments&&... arguments)
                {
                    return host_accessor{*this, std::forward<Arguments>(arguments)...};
                }

                /**
                 * @brief Copies the elements to @p destination at the end, if a command or the host
                 *        has written the buffer.
                 *
                 * @tparam Destination An output iterator, a `std::weak_ptr` or `std::shared_ptr`, whose
                 *         memory may end earlier, or `std::nullptr_t` for no place at all.
                 */
                template <typename Destination = std::nullptr_t>
                void set_final_data(Destination destination = nullptr)
                {
                    using SushiSYCL::Api::final_data_to;
                    SushiSYCL::Api::FinalDataCallbacks final_data;
                    if constexpr (std::is_same_v<Destination, std::nullptr_t>)
                    {
                        static_cast<void>(destination);
                    }
                    else if constexpr (SushiSYCL::Api::is_iterator_v<Destination>)
                    {
                        final_data =
                            final_data_to(SushiSYCL::Api::IteratorDestination<Value, Destination>{
                                destination, part_->begin(), size()});
                    }
                    else
                    {
                        final_data = final_data_to(weak_destination(std::weak_ptr(destination)));
                    }
                    SushiSYCL::Api::require(
                        SushiSYCL::Api::set_final_data(part_->buffer(), final_data),
                        "a change of a buffer's final data");
                }

                /// @brief Says whether the data goes anywhere at the end.
                void set_write_back(bool is_enabled = true)
                {
                    SushiSYCL::Api::require(
                        SushiSYCL::Api::enable_final_data(part_->buffer(), is_enabled),
                        "a change of a buffer's final data");
                }

                /// @brief Returns whether this stands for a part of another buffer.
                [[nodiscard]] bool is_sub_buffer() const noexcept
                {
                    return part_->is_sub_buffer();
                }

                /// @brief Returns the same bytes as @p extent elements of the type @p Other.
                /// @throws exception with `errc::invalid` when those have another number of bytes.
                template <typename Other, int OtherDimensions>
                [[nodiscard]] auto reinterpret(range<OtherDimensions> extent) const
                {
                    using Allocator =
                        typename std::allocator_traits<AllocatorT>::template rebind_alloc<Other>;
                    SushiSYCL::Api::require_of_buffer(
                        extent.size() * sizeof(Other) == byte_size(),
                        "a buffer keeps its number of bytes when it is seen as another type");
                    return buffer<Other, OtherDimensions, Allocator>(part_, extent,
                                                                     Allocator(allocator_));
                }

                /// @brief Returns the same bytes as elements of the type @p Other.
                /// @throws exception with `errc::invalid` when the bytes are no whole number of them.
                template <typename Other, int OtherDimensions = Dimensions,
                          std::enable_if_t<OtherDimensions == 1 || (OtherDimensions == Dimensions &&
                                                                    sizeof(Other) == sizeof(T)),
                                           int> = 0>
                [[nodiscard]] auto reinterpret() const
                {
                    if constexpr (OtherDimensions == Dimensions && sizeof(Other) == sizeof(T))
                    {
                        return reinterpret<Other>(extent_);
                    }
                    else
                    {
                        return reinterpret<Other>(range<1>(byte_size() / sizeof(Other)));
                    }
                }

                /// @brief Returns whether the buffer was made with a @p Property.
                template <typename Property>
                [[nodiscard]] bool has_property() const noexcept
                {
                    return part_->properties().template has_property<Property>();
                }

                /// @brief Returns the @p Property the buffer was made with.
                /// @throws exception with `errc::invalid` when it was made without one.
                template <typename Property>
                [[nodiscard]] Property get_property() const
                {
                    SushiSYCL::Api::require_of_buffer(has_property<Property>(),
                                                      "the buffer was made without the property");
                    return part_->properties().template get_property<Property>();
                }

                friend bool operator==(const buffer& left, const buffer& right) noexcept
                {
                    return left.part_ == right.part_;
                }

                friend bool operator!=(const buffer& left, const buffer& right) noexcept
                {
                    return !(left == right);
                }

            private:
                using Part = std::shared_ptr<const SushiSYCL::Api::BufferPart>;

                template <typename, int, typename>
                friend class buffer;

                friend struct SushiSYCL::Api::BufferParts;
                friend struct std::hash<buffer>;

                /// @brief Stands for @p part, which has @p extent elements.
                buffer(Part part, const range<Dimensions>& extent, const AllocatorT& allocator)
                    : part_(std::move(part)), extent_(extent), allocator_(allocator)
                {
                }

                /// @brief Stands for all elements of @p part.
                buffer(Part part, const AllocatorT& allocator)
                    : part_(std::move(part)),
                      extent_(part_->size() / sizeof(T)),
                      allocator_(allocator)
                {
                }

                /// @brief Makes the part for a copy of the elements from @p first to @p last.
                template <typename InputIterator>
                [[nodiscard]] static Part copy_of(InputIterator first, InputIterator last,
                                                  const AllocatorT& allocator,
                                                  const property_list& properties)
                {
                    using Category =
                        typename std::iterator_traits<InputIterator>::iterator_category;
                    if constexpr (std::is_base_of_v<std::forward_iterator_tag, Category>)
                    {
                        const auto count = static_cast<std::size_t>(std::distance(first, last));
                        return Plan(count, allocator, properties).make_from(first);
                    }
                    else
                    {
                        // Such an iterator can be followed once only.
                        const std::vector<Value> elements(first, last);
                        return Plan(elements.size(), allocator, properties)
                            .make_from(elements.begin());
                    }
                }

                /// @brief Makes the part for @p extent elements of @p whole from @p first on.
                [[nodiscard]] static Part part_of(const buffer& whole, const id<Dimensions>& first,
                                                  const range<Dimensions>& extent)
                {
                    using SushiSYCL::Api::require_of_buffer;
                    require_of_buffer(!whole.is_sub_buffer(),
                                      "a part of a buffer cannot be made from another part");
                    for (int dimension = 0; dimension < Dimensions; ++dimension)
                    {
                        require_of_buffer(first[dimension] <= whole.extent_[dimension] &&
                                              extent[dimension] <=
                                                  whole.extent_[dimension] - first[dimension],
                                          "a part of a buffer lies inside the buffer");
                    }
                    require_of_buffer(SushiSYCL::Api::is_contiguous_block(extent, whole.extent_),
                                      "the elements of a part of a buffer lie side by side");
                    return std::make_shared<const SushiSYCL::Api::BufferPart>(
                        *whole.part_,
                        SushiSYCL::Api::linear_index(first, whole.extent_) * sizeof(T),
                        extent.size() * sizeof(T));
                }

                /// @brief Returns what @p memory points to as the place for the elements.
                template <typename Target>
                [[nodiscard]] auto weak_destination(const std::weak_ptr<Target>& memory) const
                {
                    return SushiSYCL::Api::WeakDestination<Value, Target>{memory, part_->begin(),
                                                                          size()};
                }

                Part part_;
                range<Dimensions> extent_;
                AllocatorT allocator_;
        };

        template <typename InputIterator, typename AllocatorT,
                  std::enable_if_t<SushiSYCL::Api::is_iterator_v<InputIterator> &&
                                       SushiSYCL::Api::is_allocator_v<AllocatorT>,
                                   int> = 0>
        buffer(InputIterator, InputIterator, AllocatorT, const property_list& = {})
            -> buffer<typename std::iterator_traits<InputIterator>::value_type, 1, AllocatorT>;

        template <typename InputIterator,
                  std::enable_if_t<SushiSYCL::Api::is_iterator_v<InputIterator>, int> = 0>
        buffer(InputIterator, InputIterator, const property_list& = {})
            -> buffer<typename std::iterator_traits<InputIterator>::value_type, 1>;

        template <typename T, int Dimensions, typename AllocatorT,
                  std::enable_if_t<SushiSYCL::Api::is_allocator_v<AllocatorT>, int> = 0>
        buffer(const T*, const range<Dimensions>&, AllocatorT, const property_list& = {})
            -> buffer<T, Dimensions, AllocatorT>;

        template <typename T, int Dimensions>
        buffer(const T*, const range<Dimensions>&, const property_list& = {})
            -> buffer<T, Dimensions>;

        template <typename Container, typename AllocatorT,
                  std::enable_if_t<SushiSYCL::Api::is_allocator_v<AllocatorT>, int> = 0>
        buffer(Container&, AllocatorT, const property_list& = {})
            -> buffer<typename Container::value_type, 1, AllocatorT>;

        template <typename Container>
        buffer(Container&, const property_list& = {}) -> buffer<typename Container::value_type, 1>;

        /// @brief Is true: a buffer may keep the memory of the program.
        template <typename T, int Dimensions, typename AllocatorT>
        struct is_property_of<property::buffer::use_host_ptr, buffer<T, Dimensions, AllocatorT>>
            : std::true_type
        {
        };

        /// @brief Is true: a buffer may share its data with the program through a mutex.
        template <typename T, int Dimensions, typename AllocatorT>
        struct is_property_of<property::buffer::use_mutex, buffer<T, Dimensions, AllocatorT>>
            : std::true_type
        {
        };

        /// @brief Is true: a buffer may be bound to a context.
        template <typename T, int Dimensions, typename AllocatorT>
        struct is_property_of<property::buffer::context_bound, buffer<T, Dimensions, AllocatorT>>
            : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Reads the part a buffer stands for, which SYCL has no function for.
    struct BufferParts
    {
            /// @brief Returns the part of @p buffer.
            template <typename T, int Dimensions, typename AllocatorT>
            [[nodiscard]] static const BufferPart&
            part_of(const sycl::buffer<T, Dimensions, AllocatorT>& buffer) noexcept
            {
                return *buffer.part_;
            }
    };
} // namespace SushiSYCL::Api

/// @brief Hashes a buffer, so that copies of it have the same hash.
template <typename T, int Dimensions, typename AllocatorT>
struct std::hash<sycl::buffer<T, Dimensions, AllocatorT>>
{
        std::size_t operator()(const sycl::buffer<T, Dimensions, AllocatorT>& buffer) const noexcept
        {
            return std::hash<const void*>()(buffer.part_.get());
        }
};
