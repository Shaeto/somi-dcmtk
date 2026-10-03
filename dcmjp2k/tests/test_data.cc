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

#include <iostream>
#include <vector>
#include <memory>
#include <ranges>
#include <concepts>
#include <span>

// DCMTK Headers
#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dcfilefo.h"
#include "dcmtk/dcmdata/dcdeftag.h"
#include "dcmtk/dcmdata/dcdatset.h"
#include "dcmtk/dcmdata/dcuid.h"

#include "test_data.h"

namespace somi
{
namespace test
{

// Константы геометрии одного фрейма
constexpr uint16_t ROWS = 64;
constexpr uint16_t COLS = 64;
constexpr size_t FRAME_PIXEL_COUNT = ROWS * COLS;

// Концепт для типов пикселей
template<typename T>
concept PixelType = std::integral<T> && (sizeof(T) == 1 || sizeof(T) == 2);

// проверка OFCondition и возврат из функции если ошибка
#define JP2K_CHECK_COND(EXPR) \
    cond = EXPR;              \
    if (cond.bad())           \
    return cond

// Вспомогательная функция для заполнения базовых метаданных
OFCondition populate_basic_tags(DcmDataset* dataset)
{
    OFCondition cond;
    char uidBuffer[128];

    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_PatientName, "Test^PixelFormats"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_PatientID, "123456-2026"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_PatientBirthDate, "19800101"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_PatientSex, "O"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_StudyInstanceUID, "1.2.643.2.133.3.8.1.12345.1"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_SeriesInstanceUID, "1.2.643.2.133.3.8.1.12345.2"));
    JP2K_CHECK_COND(
        dataset->putAndInsertString(DCM_SOPInstanceUID, dcmGenerateUniqueIdentifier(uidBuffer, "1.2.643.2.133.3.8.1.12345.")));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_SOPClassUID, UID_SecondaryCaptureImageStorage));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_Modality, "OT"));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_ConversionType, "WSD"));

    return EC_Normal;
}

// Шаблонная функция генерации пикселей
template<PixelType T>
std::vector<uint8_t> generate_pixel_data(const DicomConfig& config)
{
    size_t total_pixel_count = FRAME_PIXEL_COUNT * config.numberOfFrames;

    if (config.samplesPerPixel == 1)
    {
        std::vector<T> typed_pixels(total_pixel_count);

        // Базовый диапазон для 12 бит (0..4095 или -2048..2047)
        double min_val = 0;
        double max_val = (1 << config.bitsStored) - 1;
        if (config.pixelRepresentation == 1)
        {  // Signed
            min_val = -(1 << (config.bitsStored - 1));
            max_val = (1 << (config.bitsStored - 1)) - 1;
        }

        // Вычисляем величину сдвига (например, 15 - 12 + 1 = 4 бита)
        const uint16_t shift_bits = config.highBit - config.bitsStored + 1;

        auto gradient = std::views::iota(0, static_cast<int>(total_pixel_count))
            | std::views::transform(
                [&](int idx)
                {
                    int frame = idx / FRAME_PIXEL_COUNT;
                    int frame_idx = idx % FRAME_PIXEL_COUNT;
                    int r = frame_idx / COLS;
                    int c = frame_idx % COLS;

                    double factor = static_cast<double>(r + c) / static_cast<double>(ROWS + COLS - 2);
                    if (frame == 1)
                    {
                        factor = 1.0 - factor;
                    }

                    // Получаем «чистое» 12-битное значение
                    auto raw_val = static_cast<T>(min_val + factor * (max_val - min_val));

                    // Применяем побитовый сдвиг влево, если данные выровнены по левому краю
                    if (shift_bits > 0)
                    {
                        // Маскируем значение, чтобы не вылезти за 12 бит перед сдвигом
                        uint16_t mask = (1 << config.bitsStored) - 1;
                        return static_cast<T>((static_cast<uint16_t>(raw_val) & mask) << shift_bits);
                    }

                    return raw_val;
                });

        std::ranges::copy(gradient, typed_pixels.begin());
        std::span<const uint8_t> byte_view(
            reinterpret_cast<const uint8_t*>(typed_pixels.data()), typed_pixels.size() * sizeof(T));
        return std::vector<uint8_t>(byte_view.begin(), byte_view.end());
    }
    else
    {
        // Для цветных форматов (samplesPerPixel == 3)
        std::vector<uint8_t> color_pixels(total_pixel_count * 3);

        for (int f = 0; f < config.numberOfFrames; ++f)
        {
            for (int r = 0; r < ROWS; ++r)
            {
                for (int c = 0; c < COLS; ++c)
                {
                    size_t idx = (f * FRAME_PIXEL_COUNT + r * COLS + c) * 3;
                    if (config.photometricInterpretation == "RGB")
                    {
                        // Сдвигаем цветовую схему для второго фрейма
                        color_pixels[idx] = static_cast<uint8_t>((f == 0) ? (r * 255) / ROWS : (c * 255) / COLS);
                        color_pixels[idx + 1] = static_cast<uint8_t>((f == 0) ? (c * 255) / COLS : (r * 255) / ROWS);
                        color_pixels[idx + 2] = static_cast<uint8_t>(128);
                    }
                    else if (config.photometricInterpretation == "YBR_FULL")
                    {
                        color_pixels[idx] = (f == 0) ? 128 : 180;
                        color_pixels[idx + 1] = static_cast<uint8_t>((f == 0) ? (r * 255) / ROWS : (c * 255) / ROWS);
                        color_pixels[idx + 2] = static_cast<uint8_t>((f == 0) ? (c * 255) / COLS : (r * 255) / ROWS);
                    }
                }
            }
        }
        return color_pixels;
    }
}

// Добавление LUT-таблиц для PALETTE COLOR
OFCondition setup_palette_lut(DcmDataset* dataset)
{
    OFCondition cond;
    uint16_t lutDescriptor[] = { 256, 0, 16 };

    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_RedPaletteColorLookupTableDescriptor, lutDescriptor, 3));
    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_GreenPaletteColorLookupTableDescriptor, lutDescriptor, 3));
    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_BluePaletteColorLookupTableDescriptor, lutDescriptor, 3));

    std::vector<uint16_t> red_lut(256), green_lut(256), blue_lut(256);
    for (int i = 0; i < 256; ++i)
    {
        red_lut[i] = static_cast<uint16_t>(i * 257);
        green_lut[i] = static_cast<uint16_t>((255 - i) * 257);
        blue_lut[i] = static_cast<uint16_t>(128 * 257);
    }

    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_RedPaletteColorLookupTableData, red_lut.data(), 256));
    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_GreenPaletteColorLookupTableData, green_lut.data(), 256));
    JP2K_CHECK_COND(dataset->putAndInsertUint16Array(DCM_BluePaletteColorLookupTableData, blue_lut.data(), 256));

    return EC_Normal;
}

// Основная функция генерации DICOM файла
OFCondition create_dicom_file(const DicomConfig& config, std::unique_ptr<DcmFileFormat>& res)
{
    OFCondition cond;
    std::unique_ptr<DcmFileFormat> fileformat = std::make_unique<DcmFileFormat>();
    DcmDataset* dataset = fileformat->getDataset();

    JP2K_CHECK_COND(populate_basic_tags(dataset));

    // Image Pixel Module Tags
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_Rows, ROWS));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_Columns, COLS));
    JP2K_CHECK_COND(dataset->putAndInsertString(DCM_PhotometricInterpretation, config.photometricInterpretation.c_str()));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_BitsAllocated, config.bitsAllocated));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_BitsStored, config.bitsStored));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_HighBit, config.highBit));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_PixelRepresentation, config.pixelRepresentation));
    JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_SamplesPerPixel, config.samplesPerPixel));

    if (config.samplesPerPixel > 1)
    {
        JP2K_CHECK_COND(dataset->putAndInsertUint16(DCM_PlanarConfiguration, config.planarConfiguration));
    }

    // Логика поддержки Multi-frame (тег количества фреймов всегда пишется строкой VR=IS)
    if (config.numberOfFrames > 1)
    {
        JP2K_CHECK_COND(dataset->putAndInsertString(DCM_NumberOfFrames, std::to_string(config.numberOfFrames).c_str()));
        // Frame Increment Pointer указывает вьюверу, как переключать кадры (поставим базовый тег FrameTime)
        JP2K_CHECK_COND(dataset->putAndInsertTagKey(DCM_FrameIncrementPointer, DCM_FrameTime));
        JP2K_CHECK_COND(dataset->putAndInsertString(DCM_FrameTime, "500"));  // 500 мс на кадр при проигрывании кино-петли
    }

    if (config.photometricInterpretation == "PALETTE COLOR")
    {
        JP2K_CHECK_COND(setup_palette_lut(dataset));
    }

    // Генерация пикселей (общий размер автоматически масштабируется под количество фреймов)
    std::vector<uint8_t> raw_pixels;
    if (config.bitsAllocated == 8)
    {
        if (config.pixelRepresentation == 1)
            raw_pixels = generate_pixel_data<int8_t>(config);
        else
            raw_pixels = generate_pixel_data<uint8_t>(config);
    }
    else
    {
        if (config.pixelRepresentation == 1)
            raw_pixels = generate_pixel_data<int16_t>(config);
        else
            raw_pixels = generate_pixel_data<uint16_t>(config);
    }

    // Запись PixelData элемента
    if (config.bitsAllocated == 8)
    {
        JP2K_CHECK_COND(dataset->putAndInsertUint8Array(DCM_PixelData, raw_pixels.data(), raw_pixels.size()));
    }
    else
    {
        JP2K_CHECK_COND(dataset->putAndInsertUint16Array(
            DCM_PixelData, reinterpret_cast<const uint16_t*>(raw_pixels.data()), raw_pixels.size() / 2));
    }

    res = std::move(fileformat);

    return EC_Normal;
}

}  // namespace test
}  // namespace somi
