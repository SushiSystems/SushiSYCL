/**************************************************************************/
/* accessor.hpp                                                           */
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
 * @file accessor.hpp
 * @brief Defines how a kernel or a host task reaches the data of a buffer.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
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
#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/buffers/buffer.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    struct AccessorParts;

    /// @brief Lets a constructor take a tag.
    template <typename Tag>
    using IfAccessTag = std::enable_if_t<is_access_tag_v<Tag>, int>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Reaches elements of a buffer in a kernel or a host task, which captures it.
         *
         * One made without a handler is a placeholder, which `handler::require` gives to a command.
         * @tparam DataT The type of the elements; `const` for an accessor that reads.
         * @tparam Dimensions 1, 2 or 3, or 0 for the one element of a buffer.
         */
        template <typename DataT, int Dimensions, access_mode AccessMode, target AccessTarget,
                  access::placeholder IsPlaceholder>
        class accessor : public SushiSYCL::Api::AccessedElements<
                             SushiSYCL::Api::AccessedValue<DataT, AccessMode>, Dimensions>
        {
                static_assert(SushiSYCL::Api::is_access_allowed_v<DataT, AccessMode>,
                              "An accessor to const data reads only.");

                using Base = SushiSYCL::Api::AccessedElements<
                    SushiSYCL::Api::AccessedValue<DataT, AccessMode>, Dimensions>;
                using Extent = typename Base::Extent;
                using Place = typename Base::Place;
                using Group = SushiSYCL::Api::AccessList;
                using Value = std::remove_const_t<DataT>;

                static constexpr int K_BUFFER_DIMENSIONS = Base::K_STORED_DIMENSIONS;

            public:
                /// @brief Is the type of `get_multi_ptr`.
                template <access::decorated IsDecorated>
                using accessor_ptr = global_ptr<typename Base::value_type, IsDecorated>;

                /// @brief Reaches no element.
                accessor() noexcept = default;

                /// @brief Reaches all of @p data once a command requires it.
                template <
                    typename Element, typename Allocator,
                    std::enable_if_t<std::is_same_v<std::remove_const_t<Element>, Value>, int> = 0>
                accessor(buffer<Element, K_BUFFER_DIMENSIONS, Allocator>& data,
                         const property_list& properties = {})
                    : accessor(data, nullptr, data.get_range(), Place(), properties)
                {
                }

                /// @brief Reaches all of @p data in the command of @p group, a handler.
                template <
                    typename Element, typename Allocator,
                    std::enable_if_t<std::is_same_v<std::remove_const_t<Element>, Value>, int> = 0>
                accessor(buffer<Element, K_BUFFER_DIMENSIONS, Allocator>& data, Group& group,
                         const property_list& properties = {})
                    : accessor(data, &group, data.get_range(), Place(), properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, Tag /*tag*/,
                         const property_list& properties = {})
                    : accessor(data, properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, Group& group, Tag /*tag*/,
                         const property_list& properties = {})
                    : accessor(data, group, properties)
                {
                }

                /// @brief Reaches the first @p shape elements of @p data once a command requires it.
                template <typename Element, typename Allocator>
                accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                         const property_list& properties = {})
                    : accessor(data, nullptr, shape, Place(), properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                         Tag /*tag*/, const property_list& properties = {})
                    : accessor(data, shape, properties)
                {
                }

                /// @brief Reaches the @p shape elements of @p data from @p offset on once a command
                /// requires it.
                template <typename Element, typename Allocator>
                accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                         id<Dimensions> offset, const property_list& properties = {})
                    : accessor(data, nullptr, shape, offset, properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, range<Dimensions> shape,
                         id<Dimensions> offset, Tag /*tag*/, const property_list& properties = {})
                    : accessor(data, shape, offset, properties)
                {
                }

                /// @brief Reaches the first @p shape elements of @p data in the command of @p group.
                template <typename Element, typename Allocator>
                accessor(buffer<Element, Dimensions, Allocator>& data, Group& group,
                         range<Dimensions> shape, const property_list& properties = {})
                    : accessor(data, &group, shape, Place(), properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, Group& group,
                         range<Dimensions> shape, Tag /*tag*/, const property_list& properties = {})
                    : accessor(data, group, shape, properties)
                {
                }

                /// @brief Reaches the @p shape elements of @p data from @p offset on in the command
                /// of @p group.
                template <typename Element, typename Allocator>
                accessor(buffer<Element, Dimensions, Allocator>& data, Group& group,
                         range<Dimensions> shape, id<Dimensions> offset,
                         const property_list& properties = {})
                    : accessor(data, &group, shape, offset, properties)
                {
                }

                /// @brief Reaches the same as without the tag.
                template <typename Element, typename Allocator, typename Tag,
                          SushiSYCL::Api::IfAccessTag<Tag> = 0>
                accessor(buffer<Element, Dimensions, Allocator>& data, Group& group,
                         range<Dimensions> shape, id<Dimensions> offset, Tag /*tag*/,
                         const property_list& properties = {})
                    : accessor(data, group, shape, offset, properties)
                {
                }

                /// @brief Reads what @p other reads; both forms of an accessor that reads, and one
                /// that reads and writes, convert to one that reads.
                template <
                    typename Other, access_mode OtherMode, access::placeholder OtherHolder,
                    std::enable_if_t<AccessMode == access_mode::read &&
                                         std::is_same_v<std::remove_const_t<Other>, Value> &&
                                         OtherMode != access_mode::write &&
                                         !(std::is_same_v<Other, DataT> &&
                                           OtherMode == AccessMode && OtherHolder == IsPlaceholder),
                                     int> = 0>
                accessor(const accessor<Other, Dimensions, OtherMode, AccessTarget, OtherHolder>&
                             other) noexcept
                    : Base(other), stand_in_(other.stand_in_), properties_(other.properties_)
                {
                }

                /// @brief Exchanges what this and @p other reach.
                void swap(accessor& other) noexcept
                {
                    std::swap(*this, other);
                }

                /// @brief Returns whether it was made without a handler.
                [[nodiscard]] bool is_placeholder() const noexcept
                {
                    return stand_in_ != nullptr;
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
                const accessor& operator=(const Value& value) const
                {
                    *this->data() = value;
                    return *this;
                }

                /// @brief Returns the buffer's first element, also when the accessor starts behind
                /// it: a plain address in a host task, and a `global_ptr` on the device.
                [[nodiscard]] auto get_pointer() const noexcept
                {
                    if constexpr (AccessTarget == target::device)
                    {
                        return global_ptr<typename Base::value_type>(this->data());
                    }
                    else
                    {
                        return this->data();
                    }
                }

                /// @brief Returns a pointer to the buffer's first element, as `get_pointer` does.
                template <access::decorated IsDecorated, target Target = AccessTarget,
                          std::enable_if_t<Target == target::device, int> = 0>
                [[nodiscard]] accessor_ptr<IsDecorated> get_multi_ptr() const noexcept
                {
                    return accessor_ptr<IsDecorated>(this->data());
                }

                friend bool operator==(const accessor& left, const accessor& right) noexcept
                {
                    return left.reaches_same(right) && left.stand_in_ == right.stand_in_;
                }

                friend bool operator!=(const accessor& left, const accessor& right) noexcept
                {
                    return !(left == right);
                }

            private:
                template <typename, int, access_mode, target, access::placeholder>
                friend class accessor;

                friend struct SushiSYCL::Api::AccessorParts;
                friend struct std::hash<accessor>;

                /// @brief Reaches the @p shape elements of @p data from @p offset on, in the command
                /// of @p group or, for null, in none yet.
                template <typename Element, typename Allocator>
                accessor(const buffer<Element, K_BUFFER_DIMENSIONS, Allocator>& data, Group* group,
                         const Extent& shape, const Place& offset, const property_list& properties)
                    : Base(nullptr, data.get_range(), shape, offset), properties_(properties)
                {
                    static_assert(std::is_same_v<std::remove_const_t<Element>, Value>,
                                  "An accessor has the element type of its buffer.");
                    const bool discards = SushiSYCL::Api::discards_data<AccessMode>(
                        data.get_range(), shape, offset, properties);
                    const SushiSYCL::Api::BufferPart& part =
                        SushiSYCL::Api::BufferParts::part_of(data);
                    if (group != nullptr)
                    {
                        this->set_data(static_cast<Value*>(group->add(
                            part,
                            SushiSYCL::Api::access_kind<AccessMode, AccessTarget>(discards))));
                        return;
                    }
                    stand_in_ = &part.stand_in(discards);
                    this->set_data(reinterpret_cast<typename Base::value_type*>(
                        const_cast<SushiSYCL::Api::StandIn*>(stand_in_)));
                }

                // A placeholder has the address of this in the word before it too, until the launch.
                const SushiSYCL::Api::StandIn* stand_in_ = nullptr;
                SushiSYCL::Api::AccessorProperties properties_;
        };

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, Tag, const property_list& = {})
            -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, const property_list& = {})
            -> accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&, Tag,
                 const property_list& = {}) -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&,
                 const property_list& = {}) -> accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, Tag,
                 const property_list& = {}) -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, const property_list& = {})
            -> accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, id<Dimensions>, Tag,
                 const property_list& = {}) -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, range<Dimensions>, id<Dimensions>,
                 const property_list& = {}) -> accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&, range<Dimensions>,
                 Tag, const property_list& = {})
            -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&, range<Dimensions>,
                 const property_list& = {}) -> accessor<T, Dimensions>;

        template <typename T, int Dimensions, typename AllocatorT, typename Tag,
                  SushiSYCL::Api::IfAccessTag<Tag> = 0>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&, range<Dimensions>,
                 id<Dimensions>, Tag, const property_list& = {})
            -> accessor<T, Dimensions, Tag::K_MODE, Tag::K_TARGET>;

        template <typename T, int Dimensions, typename AllocatorT>
        accessor(buffer<T, Dimensions, AllocatorT>&, SushiSYCL::Api::AccessList&, range<Dimensions>,
                 id<Dimensions>, const property_list& = {}) -> accessor<T, Dimensions>;

        /// @brief Is true: an accessor may need nothing the buffer held before.
        template <typename DataT, int Dimensions, access_mode AccessMode, target AccessTarget,
                  access::placeholder IsPlaceholder>
        struct is_property_of<property::no_init,
                              accessor<DataT, Dimensions, AccessMode, AccessTarget, IsPlaceholder>>
            : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes an accessor, so that copies of it have the same hash.
template <typename DataT, int Dimensions, sycl::access_mode AccessMode, sycl::target AccessTarget,
          sycl::access::placeholder IsPlaceholder>
struct std::hash<sycl::accessor<DataT, Dimensions, AccessMode, AccessTarget, IsPlaceholder>>
{
        std::size_t operator()(const sycl::accessor<DataT, Dimensions, AccessMode, AccessTarget,
                                                    IsPlaceholder>& accessor) const noexcept
        {
            return std::hash<const volatile void*>()(accessor.data());
        }
};
