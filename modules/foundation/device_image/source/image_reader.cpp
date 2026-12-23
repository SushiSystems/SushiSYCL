/**************************************************************************/
/* image_reader.cpp                                                       */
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
 * @file image_reader.cpp
 * @brief Defines the reader of device images, which checks every field before it uses it.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#include <SushiSYCL/device_image/image_reader.hpp>

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "image_layout.hpp"

namespace SushiSYCL::DeviceImage
{
    namespace
    {
        /// @brief Walks the header and the records of an image field by field.
        class FieldCursor final
        {
            public:
                /// @brief Starts at the first byte of @p bytes.
                explicit FieldCursor(std::span<const std::byte> bytes) noexcept : remaining_(bytes)
                {
                }

                /// @brief Returns whether @p count records of @p fields fields each are left.
                [[nodiscard]] bool has_records(std::uint32_t count,
                                               std::size_t fields) const noexcept
                {
                    return count <= remaining_.size() / (fields * Detail::K_FIELD_BYTES);
                }

                /**
                 * @brief Returns the next field as a number.
                 * @pre has_records() returned true for the record the field belongs to.
                 */
                [[nodiscard]] std::uint32_t next_number() noexcept
                {
                    return Detail::number_of_field(next_field());
                }

                /**
                 * @brief Returns the next field as four characters.
                 * @pre has_records() returned true for the record the field belongs to.
                 */
                [[nodiscard]] PayloadKind next_characters() noexcept
                {
                    return Detail::characters_of_field(next_field());
                }

            private:
                /// @brief Returns the next field and steps over it.
                std::span<const std::byte, Detail::K_FIELD_BYTES> next_field() noexcept
                {
                    const auto field = remaining_.first<Detail::K_FIELD_BYTES>();
                    remaining_ = remaining_.subspan(Detail::K_FIELD_BYTES);
                    return field;
                }

                /// @brief Bytes the cursor has not reached.
                std::span<const std::byte> remaining_;
        };

        /// @brief Returns the @p size bytes at @p offset, or nothing when they leave @p image.
        std::optional<std::span<const std::byte>>
        find_range(std::span<const std::byte> image, std::size_t offset, std::size_t size) noexcept
        {
            if (offset > image.size() || size > image.size() - offset)
            {
                return std::nullopt;
            }
            return image.subspan(offset, size);
        }

        /// @brief Reads a name, or nothing when it leaves @p image or does not follow @p previous.
        std::optional<std::string_view> read_name(std::span<const std::byte> image,
                                                  FieldCursor& fields, std::string_view previous)
        {
            const std::size_t offset = fields.next_number();
            const std::size_t size = fields.next_number();
            const auto range = find_range(image, offset, size);
            if (!range)
            {
                return std::nullopt;
            }
            const std::string_view name(reinterpret_cast<const char*>(range->data()), size);
            // Every list starts after the empty name, so an empty name is refused here as well.
            if (name <= previous)
            {
                return std::nullopt;
            }
            return name;
        }

        /// @brief Reads a payload, or nothing when it is misplaced or no zero byte follows it.
        std::optional<Payload> read_payload(std::span<const std::byte> image, FieldCursor& fields)
        {
            const PayloadKind kind = fields.next_characters();
            const std::size_t offset = fields.next_number();
            const std::size_t size = fields.next_number();
            const auto range = find_range(image, offset, size + 1);
            if (!range || offset % K_IMAGE_ALIGNMENT != 0 || range->back() != std::byte{0})
            {
                return std::nullopt;
            }
            return Payload{kind, range->first(size)};
        }

        /// @brief Reads @p count kernel names, or nothing when one of them is malformed.
        std::optional<std::vector<std::string_view>>
        read_kernel_names(std::span<const std::byte> image, FieldCursor& fields,
                          std::uint32_t count)
        {
            if (!fields.has_records(count, Detail::K_KERNEL_FIELDS))
            {
                return std::nullopt;
            }
            std::vector<std::string_view> names;
            names.reserve(count);
            std::string_view previous;
            for (std::uint32_t index = 0; index < count; ++index)
            {
                const auto name = read_name(image, fields, previous);
                if (!name)
                {
                    return std::nullopt;
                }
                names.push_back(*name);
                previous = *name;
            }
            return names;
        }

        /// @brief Reads @p count payloads, or nothing when one of them is malformed.
        std::optional<std::vector<Payload>> read_payloads(std::span<const std::byte> image,
                                                          FieldCursor& fields, std::uint32_t count)
        {
            if (!fields.has_records(count, Detail::K_PAYLOAD_FIELDS))
            {
                return std::nullopt;
            }
            std::vector<Payload> payloads;
            payloads.reserve(count);
            for (std::uint32_t index = 0; index < count; ++index)
            {
                const auto payload = read_payload(image, fields);
                if (!payload)
                {
                    return std::nullopt;
                }
                payloads.push_back(*payload);
            }
            return payloads;
        }

        /// @brief Reads a target with its kernels and payloads, or nothing when one is malformed.
        std::optional<ImageTarget> read_target(std::span<const std::byte> image,
                                               FieldCursor& fields, std::string_view previous)
        {
            if (!fields.has_records(1, Detail::K_TARGET_FIELDS))
            {
                return std::nullopt;
            }
            const auto name = read_name(image, fields, previous);
            const std::uint32_t kernel_count = fields.next_number();
            const std::uint32_t payload_count = fields.next_number();
            if (!name)
            {
                return std::nullopt;
            }
            auto kernel_names = read_kernel_names(image, fields, kernel_count);
            if (!kernel_names)
            {
                return std::nullopt;
            }
            auto payloads = read_payloads(image, fields, payload_count);
            if (!payloads)
            {
                return std::nullopt;
            }
            return ImageTarget{*name, *std::move(kernel_names), *std::move(payloads)};
        }

        /// @brief Reads an image of format version 1, or nothing when it breaks a rule of it.
        std::optional<Image> read_version_1(std::span<const std::byte> bytes)
        {
            FieldCursor fields(bytes.subspan(Detail::K_PREFIX_FIELDS * Detail::K_FIELD_BYTES));
            if (bytes.size() % K_IMAGE_ALIGNMENT != 0 ||
                !fields.has_records(1, Detail::K_HEADER_FIELDS))
            {
                return std::nullopt;
            }
            const std::uint32_t flags = fields.next_number();
            const std::uint32_t target_count = fields.next_number();
            if ((flags & ~Detail::K_FLAG_IDS_FIT_IN_INT) != 0 ||
                !fields.has_records(target_count, Detail::K_TARGET_FIELDS))
            {
                return std::nullopt;
            }

            Image image{(flags & Detail::K_FLAG_IDS_FIT_IN_INT) != 0, {}};
            image.targets.reserve(target_count);
            std::string_view previous;
            for (std::uint32_t index = 0; index < target_count; ++index)
            {
                auto target = read_target(bytes, fields, previous);
                if (!target)
                {
                    return std::nullopt;
                }
                previous = target->name;
                image.targets.push_back(*std::move(target));
            }
            return image;
        }
    } // namespace

    ImageReadResult read_image(std::span<const std::byte> bytes)
    {
        FieldCursor prefix(bytes);
        if (!prefix.has_records(1, Detail::K_PREFIX_FIELDS) ||
            prefix.next_characters() != Detail::K_MAGIC)
        {
            return {ImageReadStatus::NotAnImage, 0, {}};
        }
        const std::uint32_t format_version = prefix.next_number();
        if (format_version != 1)
        {
            return {ImageReadStatus::UnsupportedVersion, format_version, {}};
        }
        auto image = read_version_1(bytes);
        if (!image)
        {
            return {ImageReadStatus::Malformed, format_version, {}};
        }
        return {ImageReadStatus::Ok, format_version, *std::move(image)};
    }
} // namespace SushiSYCL::DeviceImage
