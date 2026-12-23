/**************************************************************************/
/* image_writer.cpp                                                       */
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
 * @file image_writer.cpp
 * @brief Defines the writer of device images: it orders the names, measures the image and fills it.
 * @author Mustafa Garip
 * @see modules/foundation/device_image/README.md
 */

#include <SushiSYCL/device_image/image_writer.hpp>

#include <algorithm>
#include <functional>
#include <limits>
#include <span>
#include <string_view>
#include <utility>

#include "image_layout.hpp"

namespace SushiSYCL::DeviceImage
{
    namespace
    {
        /// @brief Returns the first aligned position at or after @p position.
        constexpr std::size_t align_up(std::size_t position) noexcept
        {
            return (position + K_IMAGE_ALIGNMENT - 1) / K_IMAGE_ALIGNMENT * K_IMAGE_ALIGNMENT;
        }

        /// @brief Returns where the next payload starts after one of @p size bytes at @p position.
        constexpr std::size_t position_after_payload(std::size_t position,
                                                     std::size_t size) noexcept
        {
            return align_up(position + size + 1);
        }

        /// @brief Returns the status of a list of names in ascending order.
        ImageWriteStatus check_names(std::span<const std::string_view> names) noexcept
        {
            if (!names.empty() && names.front().empty())
            {
                return ImageWriteStatus::EmptyName;
            }
            return std::ranges::adjacent_find(names) == names.end()
                       ? ImageWriteStatus::Ok
                       : ImageWriteStatus::DuplicateName;
        }

        /// @brief Puts the targets and their kernels in ascending order and checks the names.
        ImageWriteStatus order_names(Image& image)
        {
            std::ranges::sort(image.targets, std::less<>{}, &ImageTarget::name);
            std::vector<std::string_view> target_names;
            target_names.reserve(image.targets.size());
            for (ImageTarget& target : image.targets)
            {
                target_names.push_back(target.name);
                std::ranges::sort(target.kernel_names);
                const ImageWriteStatus status = check_names(target.kernel_names);
                if (status != ImageWriteStatus::Ok)
                {
                    return status;
                }
            }
            return check_names(target_names);
        }

        /// @brief Holds where the parts of an image start and where the last one ends.
        struct ImageParts
        {
                std::size_t names = 0;    /**< Start of the characters of the names. */
                std::size_t payloads = 0; /**< Start of the first payload. */
                std::size_t end = 0;      /**< Size of the image. */
        };

        /// @brief Returns where the parts of @p image go.
        ImageParts measure_parts(const Image& image) noexcept
        {
            std::size_t fields = Detail::K_PREFIX_FIELDS + Detail::K_HEADER_FIELDS;
            std::size_t characters = 0;
            for (const ImageTarget& target : image.targets)
            {
                fields += Detail::K_TARGET_FIELDS +
                          target.kernel_names.size() * Detail::K_KERNEL_FIELDS +
                          target.payloads.size() * Detail::K_PAYLOAD_FIELDS;
                characters += target.name.size();
                for (const std::string_view kernel : target.kernel_names)
                {
                    characters += kernel.size();
                }
            }

            ImageParts parts;
            parts.names = fields * Detail::K_FIELD_BYTES;
            parts.payloads = align_up(parts.names + characters);
            parts.end = parts.payloads;
            for (const ImageTarget& target : image.targets)
            {
                for (const Payload& payload : target.payloads)
                {
                    parts.end = position_after_payload(parts.end, payload.bytes.size());
                }
            }
            return parts;
        }

        /// @brief Fills a zeroed image: the records in order, each name and payload in its part.
        class ImageFiller final
        {
            public:
                /**
                 * @brief Starts at the parts measure_parts() found.
                 * @param bytes Zeroed memory of `parts.end` bytes that outlives the filler.
                 */
                ImageFiller(std::span<std::byte> bytes, const ImageParts& parts) noexcept
                    : bytes_(bytes), name_position_(parts.names), payload_position_(parts.payloads)
                {
                }

                /// @brief Appends a field that holds @p value, which fits in 32 bits.
                void put_number(std::size_t value)
                {
                    put_field(Detail::field_of_number(static_cast<std::uint32_t>(value)));
                }

                /// @brief Appends a field that holds four characters.
                void put_characters(const PayloadKind& characters)
                {
                    put_field(Detail::field_of_characters(characters));
                }

                /// @brief Appends the offset and size of @p name and stores its characters.
                void put_name(std::string_view name)
                {
                    put_number(name_position_);
                    put_number(name.size());
                    std::ranges::copy(std::as_bytes(std::span(name)),
                                      bytes_.subspan(name_position_).begin());
                    name_position_ += name.size();
                }

                /// @brief Appends the record of @p payload and stores its bytes.
                void put_payload(const Payload& payload)
                {
                    put_characters(payload.kind);
                    put_number(payload_position_);
                    put_number(payload.bytes.size());
                    std::ranges::copy(payload.bytes, bytes_.subspan(payload_position_).begin());
                    payload_position_ =
                        position_after_payload(payload_position_, payload.bytes.size());
                }

            private:
                /// @brief Appends @p field to the records.
                void put_field(const Detail::Field& field)
                {
                    std::ranges::copy(field, bytes_.subspan(field_position_).begin());
                    field_position_ += field.size();
                }

                /// @brief The image.
                std::span<std::byte> bytes_;

                /// @brief Where the next field goes.
                std::size_t field_position_ = 0;

                /// @brief Where the characters of the next name go.
                std::size_t name_position_;

                /// @brief Where the bytes of the next payload go.
                std::size_t payload_position_;
        };

        /// @brief Writes the record of @p target, then those of its kernels and payloads.
        void put_target(ImageFiller& filler, const ImageTarget& target)
        {
            filler.put_name(target.name);
            filler.put_number(target.kernel_names.size());
            filler.put_number(target.payloads.size());
            for (const std::string_view kernel : target.kernel_names)
            {
                filler.put_name(kernel);
            }
            for (const Payload& payload : target.payloads)
            {
                filler.put_payload(payload);
            }
        }
    } // namespace

    ImageWriteResult write_image(Image image)
    {
        const ImageWriteStatus status = order_names(image);
        if (status != ImageWriteStatus::Ok)
        {
            return {status, {}};
        }
        const ImageParts parts = measure_parts(image);
        if (parts.end > std::numeric_limits<std::uint32_t>::max())
        {
            return {ImageWriteStatus::TooLarge, {}};
        }

        std::vector<std::byte> bytes(parts.end);
        ImageFiller filler(bytes, parts);
        filler.put_characters(Detail::K_MAGIC);
        filler.put_number(K_FORMAT_VERSION);
        filler.put_number(image.ids_fit_in_int ? Detail::K_FLAG_IDS_FIT_IN_INT : 0);
        filler.put_number(image.targets.size());
        for (const ImageTarget& target : image.targets)
        {
            put_target(filler, target);
        }
        return {ImageWriteStatus::Ok, std::move(bytes)};
    }
} // namespace SushiSYCL::DeviceImage
