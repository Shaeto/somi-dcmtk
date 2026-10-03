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

#ifndef SOMI_DCMTK_JP2K_TEST_DATA_H
#define SOMI_DCMTK_JP2K_TEST_DATA_H

#include <string>
#include <cstdint>
#include <memory>
#include <concepts>
#include <span>
#include <climits>
#include <algorithm>
#include <optional>
#include <numeric>
#include <cmath>

// DCMTK Headers
#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dcfilefo.h"

namespace somi
{
namespace test
{

struct DicomConfig
{
    std::string filename;
    std::string photometricInterpretation;  // MONOCHROME1, MONOCHROME2, RGB, PALETTE COLOR, YBR_FULL
    uint16_t bitsAllocated;
    uint16_t bitsStored;
    uint16_t highBit;
    uint16_t pixelRepresentation;  // 0 = Unsigned, 1 = Signed
    uint16_t samplesPerPixel;      // 1 для ЧБ и Палитры, 3 для RGB/YBR
    uint16_t planarConfiguration;  // 0 = Interleaved, 1 = Planar
    int32_t numberOfFrames;        // Количество фреймов: 1 или 2
};

// генератор тестового набора данных
OFCondition create_dicom_file(const DicomConfig& config, std::unique_ptr<DcmFileFormat>& res);

template<typename T>
concept IntegralType = std::integral<T> && !std::same_as<T, bool>;

/**
 * @brief Поэлементно сравнивает два массива одинаковой длины с учетом битовых смещений.
 *
 * @tparam T Тип элементов массива
 * @param a Первый массив
 * @param b Второй массив
 * @param bit_width Количество сравниваемых бит в каждом элементе
 * @param offset_a Смещение значимых бит в массиве a (от 0-го бита)
 * @param offset_b Смещение значимых бит в массиве b (от 0-го бита)
 * @return int 0 если все элементы равны, <0 если первый отличающийся элемент a[i] < b[i], >0 если a[i] > b[i]
 */
template<IntegralType T>
constexpr int bit_memcmp(std::span<const T> a, std::span<const T> b, size_t bit_width, size_t offset_a = 0, size_t offset_b = 0)
{
    // Гарантируем, что массивы одинаковой длины
    if (a.size() < b.size())
        return -1;
    if (a.size() > b.size())
        return 1;

    if (bit_width == 0 || a.empty())
        return 0;

    constexpr size_t total_bits = sizeof(T) * CHAR_BIT;
    using UT = std::make_unsigned_t<T>;

    // Защита от выхода за границы разрядности типа
    if (offset_a >= total_bits || offset_b >= total_bits)
        return 0;
    if (offset_a + bit_width > total_bits)
        bit_width = total_bits - offset_a;
    if (offset_b + bit_width > total_bits)
        bit_width = total_bits - offset_b;

    // Общая маска для выровненных бит (создается от 0-го бита)
    const UT alignment_mask = (bit_width == total_bits) ? ~static_cast<UT>(0) : ((static_cast<UT>(1) << bit_width) - 1);

    const size_t size = a.size();
    for (size_t i = 0; i < size; ++i)
    {
        // Извлекаем значимые биты из a[i] и b[i], сдвигая их к общему 0-му биту
        const UT val_a = (static_cast<UT>(a[i]) >> offset_a) & alignment_mask;
        const UT val_b = (static_cast<UT>(b[i]) >> offset_b) & alignment_mask;

        if (val_a != val_b)
        {
            return (val_a < val_b) ? -1 : 1;
        }
    }

    // все элементы совпали
    return 0;
}

/**
 * @brief Расчет PSNR для знаковых и беззнаковых типов с независимой нормализацией буферов.
 *
 * @param original Срез оригинальных пикселей
 * @param decoded Срез декодированных пикселей
 * @param bit_depth Количество значащих (полезных) бит (например, 8, 10, 12)
 * @param orig_right_shift Сдвиг вправо для оригинального буфера
 * @param dec_right_shift Сдвиг вправо для декодированного буфера
 */
template<IntegralType T>
[[nodiscard]] std::optional<double> calculate_psnr_normalized(std::span<const T> original,
    std::span<const T> decoded,
    unsigned int bit_depth,
    unsigned int orig_right_shift = 0,
    unsigned int dec_right_shift = 0)
{
    if (original.empty() || original.size() != decoded.size())
    {
        throw std::invalid_argument("The array sizes differ");
    }

    constexpr unsigned int total_bits = sizeof(T) * 8;
    if (bit_depth == 0 || (bit_depth + orig_right_shift) > total_bits || (bit_depth + dec_right_shift) > total_bits)
    {
        throw std::invalid_argument("Incorrect bit_depth or shift configuration");
    }

    // Пиковый размах сигнала
    const double max_value = static_cast<double>((1ULL << bit_depth) - 1);

    // Вычисляем левые сдвиги для выравнивания знака к краю типа T
    const unsigned int orig_left_shift = total_bits - (bit_depth + orig_right_shift);
    const unsigned int dec_left_shift = total_bits - (bit_depth + dec_right_shift);

    // Лямбда-генератор для создания функции нормализации под конкретный сдвиг
    auto make_normalizer = [bit_depth](unsigned int left_shift, unsigned int right_shift)
    {
        return [left_shift, right_shift, bit_depth](T val) noexcept -> double
        {
            if constexpr (std::signed_integral<T>)
            {
                // Для знаковых: выталкиваем мусор влево, затем арифметически сдвигаем вправо
                T aligned = (val << left_shift) >> (left_shift + right_shift);
                return static_cast<double>(aligned);
            }
            else
            {
                // Для беззнаковых: сдвигаем и накладываем маску полезных бит
                T mask = static_cast<T>((1ULL << bit_depth) - 1);
                return static_cast<double>((val >> right_shift) & mask);
            }
        };
    };

    auto normalize_orig = make_normalizer(orig_left_shift, orig_right_shift);
    auto normalize_dec = make_normalizer(dec_left_shift, dec_right_shift);

    // Последовательный расчет SSE
    double sse = std::transform_reduce(original.begin(),
        original.end(),
        decoded.begin(),
        0.0,
        std::plus<>(),
        [&](T orig, T dec) noexcept
        {
            double orig_norm = normalize_orig(orig);
            double dec_norm = normalize_dec(dec);
            double diff = orig_norm - dec_norm;
            return diff * diff;
        });

    double mse = sse / static_cast<double>(original.size());
    if (mse == 0.0)
        return std::nullopt;

    return 10.0 * std::log10((max_value * max_value) / mse);
}

}  // namespace test
}  // namespace somi

#endif  // SOMI_DCMTK_JP2K_TEST_DATA_H
