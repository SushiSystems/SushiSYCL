/**************************************************************************/
/* host_accessor.hpp                                                      */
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
 * @file host_accessor.hpp
 * @brief Defines how the host reaches the data of a buffer.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_tags.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/access_modes/accessor_declarations.hpp>
#include <SushiSYCL/access_modes/no_init.hpp>
#include <SushiSYCL/accessors/accessed_elements.hpp>
#include <SushiSYCL/accessors/accessor_arguments.hpp>
#include <SushiSYCL/accessors/accessor_properties.hpp>
#include <SushiSYCL/buffers/access_kind.hpp>
#include <SushiSYCL/buffers/buffer.hpp>
#include <SushiSYCL/buffers/shared_buffer_access.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    /// @brief Lets a constructor of a host accessor take a tag of the device.
    template <typename Tag>
    using IfHostTag = std::enable_if_t<is_access_tag_v<Tag>, int>;

    /// @brief Waits until the host has the data of @p part and returns what holds the access.
    /// @param address Gets the address of the part's first byte.
    [[nodiscard]] inline std::shared_ptr<HostAccess>
    hold_on_host(const BufferPart& part, const AccessKind& kind, void*& address)
    {
        HostAccess* held = nullptr;
        void* memory = nullptr;
        require(begin_host_access(
                    {&part.buffer(), part.begin(), part.size(), true, kind.needs_data, kind.writes},
                    held, memory),
                "a host accessor");
        address = static_cast<std::byte*>(memory) + part.begin();
        return std::shared_ptr<HostAccess>(held, &end_host_access);
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Reaches elements of a buffer on the host.
         *
         * Making one waits for the data, and commands in conflict with it wait for its last copy.
         * @tparam DataT The type of the elements; `const` for an accessor that reads.
         * @tparam Dimensions 1, 2 or 3, or 0 for the one element of a buffer.
         */
        template <typename DataT, int Dimensions, access_mode AccessMode>
        class host_accessor : public SushiSYCL::Api::AccessedElements<
                                  SushiSYCL::Api::AccessedValue<DataT, AccessMode>, Dimensions>
        {
                static_assert(SushiSYCL::Api::is_access_allowed_v<DataT, AccessMode>,
                              "An accessor to const data reads only.");

                using Base = SushiSYCL::Api::AccessedElements<
                    SushiSYCL::Api::AccessedValue<DataT, AccessMode>, Dimensions>;
                using Extent = typename Base::Extent;
                using Place = typename Base::Place;
                using Value = std::remove_const_t<DataT>;

                static constexpr int K_BUFFER_DIMENSIONS = Base::K_STORED_DIMENSIONS;

            public:
                /// @brief Reaches no element.
                host_accessor() noexcept = default;

                /// @brief Reaches all of @p data.
                template <
                    typename Element, typename Allocator,
                    std::enable_if_t<std::is_same_v<std::remove_const_t<Element>, Value>, int> = 0>
                host_accessor(buffer<Element, K_BUFFER_DIMENSIONS, Allocator>& data,
                              const property_list& properties = {})
                    : host_accessor(data, data.get_range(), Place(), properties, Made())
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfHostTag<Tag> = 0>
                host_accessor(buffer<Element, Dimensions, Allocator>& data, Tag /*tag*/,
                              const property_list& properties = {})
                    : host_accessor(data, properties)
                {
                }

                /// @brief Reaches the first @p shape elements of @p data.
                template <typename Element, typename Allocator>
                host_accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                              const property_list& properties = {})
                    : host_accessor(data, shape, Place(), properties, Made())
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfHostTag<Tag> = 0>
                host_accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                              Tag /*tag*/, const property_list& properties = {})
                    : host_accessor(data, shape, properties)
                {
                }

                /// @brief Reaches the @p shape elements of @p data from @p offset on.
                template <typename Element, typename Allocator>
                host_accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                              id<Dimensions> offset, const property_list& properties = {})
                    : host_accessor(data, shape, offset, properties, Made())
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfHostTag<Tag> = 0>
                host_accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                              id<Dimensions> offset, Tag /*tag*/,
                              const property_list& properties = {})
                    : host_accessor(data, shape, offset, properties)
                {
                }

                /// @brief Reads what @p other reads; both forms of an accessor that reads, and one
                /// that reads and writes, convert to one that reads.
                template <
                    typename Other, access_mode OtherMode,
                    std::enable_if_t<AccessMode == access_mode::read &&
                                         std::is_same_v<std::remove_const_t<Other>, Value> &&
                                         OtherMode != access_mode::write &&
                                         !(std::is_same_v<Other, DataT> && OtherMode == AccessMode),
                                     int> = 0>
                host_accessor(const host_accessor<Other, Dimensions, OtherMode>& other) noexcept
                    : Base(other), held_(other.held_), properties_(other.properties_)
                {
                }

                /// @brief Exchanges what this and @p other reach.
                void swap(host_accessor& other) noexcept
                {
                    std::swap(*this, other);
                }

                /// @brief Returns whether the accessor was made with a @p Property.
                template <typename Property>
                [[nodiscard]] bool has_property() const noexcept
                {
                    return properties_.template has<Property>();
                }

                /// @brief Returns the @p Property the accessor was made with.
                /// @throws exception with `errc::invalid` when it was made without one.
                template <typename Property>
                [[nodiscard]] Property get_property() const
                {
                    return properties_.template get<Property>();
                }

                /// @brief Writes @p value to the one element.
                template <int Count = Dimensions,
                          std::enable_if_t<Count == 0 && AccessMode != access_mode::read, int> = 0>
                const host_accessor& operator=(const Value& value) const
                {
                    *this->data() = value;
                    return *this;
                }

                /// @brief Returns the address of the buffer's first element, also when the accessor
                /// starts behind it.
                [[nodiscard]] std::add_pointer_t<typename Base::value_type>
                get_pointer() const noexcept
                {
                    return this->data();
                }

                friend bool operator==(const host_accessor& left,
                                       const host_accessor& right) noexcept
                {
                    return left.held_ == right.held_ && left.reaches_same(right);
                }

                friend bool operator!=(const host_accessor& left,
                                       const host_accessor& right) noexcept
                {
                    return !(left == right);
                }

            private:
                template <typename, int, access_mode>
                friend class host_accessor;

                friend struct std::hash<host_accessor>;

                /// @brief Names the constructor the others call.
                struct Made
                {
                };

                /// @brief Reaches the @p shape elements of @p data from @p offset on.
                template <typename Element, typename Allocator>
                host_accessor(const buffer<Element, K_BUFFER_DIMENSIONS, Allocator>& data,
                              const Extent& shape, const Place& offset,
                              const property_list& properties, Made /*made*/)
                    : Base(nullptr, data.get_range(), shape, offset), properties_(properties)
                {
                    static_assert(std::is_same_v<std::remove_const_t<Element>, Value>,
                                  "An accessor has the element type of its buffer.");
                    const bool discards = SushiSYCL::Api::discards_data<AccessMode>(
                        data.get_range(), shape, offset, properties);
                    void* address = nullptr;
                    held_ = SushiSYCL::Api::hold_on_host(
                        SushiSYCL::Api::BufferParts::part_of(data),
                        SushiSYCL::Api::access_kind<AccessMode, target::host_task>(discards),
                        address);
                    this->set_data(static_cast<Value*>(address));
                }

                std::shared_ptr<SushiSYCL::Api::HostAccess> held_;
                SushiSYCL::Api::AccessorProperties properties_;
        };

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfHostTag<Tag> = 0>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, Tag, const property_list& = {})
            -> host_accessor<T, Dimensions, Tag::K_MODE>;

        template <typename T, int Dimensions, typename AllocatorT>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, const property_list& = {})
            -> host_accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfHostTag<Tag> = 0>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, Tag,
                      const property_list& = {}) -> host_accessor<T, Dimensions, Tag::K_MODE>;

        template <typename T, int Dimensions, typename AllocatorT>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>,
                      const property_list& = {}) -> host_accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfHostTag<Tag> = 0>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, id<Dimensions>, Tag,
                      const property_list& = {}) -> host_accessor<T, Dimensions, Tag::K_MODE>;

        template <typename T, int Dimensions, typename AllocatorT>
        host_accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, id<Dimensions>,
                      const property_list& = {}) -> host_accessor<T, Dimensions>;

        /// @brief Is true: an accessor may need nothing the buffer held before.
        template <typename DataT, int Dimensions, access_mode AccessMode>
        struct is_property_of<property::no_init, host_accessor<DataT, Dimensions, AccessMode>>
            : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a host accessor, so that copies of it have the same hash.
template <typename DataT, int Dimensions, sycl::access_mode AccessMode>
struct std::hash<sycl::host_accessor<DataT, Dimensions, AccessMode>>
{
        std::size_t operator()(
            const sycl::host_accessor<DataT, Dimensions, AccessMode>& accessor) const noexcept
        {
            return std::hash<const void*>()(accessor.held_.get());
        }
};
