/*
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Copyright (C) 2026 Evgeny Sabelskiy <evgeny.sabelskiy@yandex.ru>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://gnu.org>.
 * ---
 * This file is based on source code from DCMTK (DICOM Toolkit),
 * Copyright (C) 1994-2026, OFFIS e.V. All rights reserved.
 */

#ifndef OF_STRING_VIEW_H
#define OF_STRING_VIEW_H

#include "dcmtk/config/osconfig.h" /* include OS specific configuration first */

#include <string_view>
#include <cstddef>
#include <concepts>
#include <type_traits>

#include <string_view>
#include <concepts>
#include <type_traits>

#include <string_view>
#include <concepts>
#include <type_traits>

using OFStringView = std::string_view;

class OFNullableStringView
{
public:
    constexpr OFNullableStringView() noexcept : view_()
    {
    }

    constexpr OFNullableStringView(std::nullptr_t) noexcept : view_()
    {
    }

    template<typename T>
        requires std::is_same_v<std::decay_t<T>, const char*>
    constexpr OFNullableStringView(T str) noexcept : view_(str ? std::string_view(str) : std::string_view())
    {
    }

    template<typename T>
        requires std::convertible_to<T, std::string_view> && (!std::is_same_v<std::decay_t<T>, const char*>)
        && (!std::is_same_v<std::decay_t<T>, std::nullptr_t>)
    constexpr OFNullableStringView(T&& str) noexcept : view_(std::forward<T>(str))
    {
    }

    constexpr operator std::string_view() const noexcept
    {
        return view_;
    }

    [[nodiscard]] constexpr std::string_view value() const noexcept
    {
        return view_;
    }

    [[nodiscard]] constexpr bool empty() const noexcept
    {
        return view_.empty();
    }

    constexpr bool operator==(const OFNullableStringView&) const noexcept = default;
    constexpr bool operator==(std::string_view other) const noexcept
    {
        return view_ == other;
    }

private:
    std::string_view view_;
};

#endif /* OF_STRING_VIEW_H */
