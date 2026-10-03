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

#include "dcmtk/config/osconfig.h" /* make sure OS specific configuration is included first */

#include "dcmtk/ofstd/oftest.h"
#include "dcmtk/ofstd/ofdiag.h"
#include "dcmtk/dcmdata/dcdict.h"
#include "dcmtk/dcmdata/dcdeftag.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"  /* for dcmjp2k typedefs */
#include "dcmtk/dcmimage/diregist.h" /* include to support color images */
#include "dcmtk/dcmjp2k/djdecode.h"  /* for class DJ2KDecoderRegistration */
#include "dcmtk/dcmjp2k/djencode.h"  /* for class DJ2KEncoderRegistration */
#include "dcmtk/dcmjp2k/djrparam.h"  /* for class DJ2KRepresentationParameter */

#include "dcmtk/dcmjp2k/invocable.h" /* for somi::scope_guard */

#include "test_data.h"

#include <string.h>

namespace
{
// Вектор конфигураций тестовых данных
const std::vector<somi::test::DicomConfig> target_files = {

    // MONOCHROME2 (со знаками и без, 1 и 2 фрейма)
    { "sample_MONOCHROME2_u8_1f.dcm", "MONOCHROME2", 8, 8, 7, 0, 1, 0, 1 },
    { "sample_MONOCHROME2_u8_2f.dcm", "MONOCHROME2", 8, 8, 7, 0, 1, 0, 2 },
    { "sample_MONOCHROME2_s8_1f.dcm", "MONOCHROME2", 8, 8, 7, 1, 1, 0, 1 },
    { "sample_MONOCHROME2_s8_2f.dcm", "MONOCHROME2", 8, 8, 7, 1, 1, 0, 2 },
    { "sample_MONOCHROME2_u16_1f.dcm", "MONOCHROME2", 16, 16, 15, 0, 1, 0, 1 },
    { "sample_MONOCHROME2_u16_2f.dcm", "MONOCHROME2", 16, 16, 15, 0, 1, 0, 2 },
    { "sample_MONOCHROME2_s16_1f.dcm", "MONOCHROME2", 16, 16, 15, 1, 1, 0, 1 },
    { "sample_MONOCHROME2_s16_2f.dcm", "MONOCHROME2", 16, 16, 15, 1, 1, 0, 2 },
    { "sample_MONOCHROME2_u12_1f.dcm", "MONOCHROME2", 16, 12, 11, 0, 1, 0, 1 },
    { "sample_MONOCHROME2_s12_2f.dcm", "MONOCHROME2", 16, 12, 11, 1, 1, 0, 2 },

    // MONOCHROME1 (со знаками и без, 1 и 2 фрейма)
    { "sample_MONOCHROME1_u8_1f.dcm", "MONOCHROME1", 8, 8, 7, 0, 1, 0, 1 },
    { "sample_MONOCHROME1_u8_2f.dcm", "MONOCHROME1", 8, 8, 7, 0, 1, 0, 2 },
    { "sample_MONOCHROME1_s8_1f.dcm", "MONOCHROME1", 8, 8, 7, 1, 1, 0, 1 },
    { "sample_MONOCHROME1_s8_2f.dcm", "MONOCHROME1", 8, 8, 7, 1, 1, 0, 2 },
    { "sample_MONOCHROME1_u16_1f.dcm", "MONOCHROME1", 16, 16, 15, 0, 1, 0, 1 },
    { "sample_MONOCHROME1_u16_2f.dcm", "MONOCHROME1", 16, 16, 15, 0, 1, 0, 2 },
    { "sample_MONOCHROME1_s16_1f.dcm", "MONOCHROME1", 16, 16, 15, 1, 1, 0, 1 },
    { "sample_MONOCHROME1_s16_2f.dcm", "MONOCHROME1", 16, 16, 15, 1, 1, 0, 2 },
    { "sample_MONOCHROME1_u12_2f.dcm", "MONOCHROME1", 16, 12, 11, 0, 1, 0, 2 },
    { "sample_MONOCHROME1_s12_1f.dcm", "MONOCHROME1", 16, 12, 11, 1, 1, 0, 1 },

    { "sample_MONOCHROME2_u12_shift_1f.dcm", "MONOCHROME2", 16, 12, 15, 0, 1, 0, 1 },
    { "sample_MONOCHROME2_s12_shift_1f.dcm", "MONOCHROME2", 16, 12, 15, 1, 1, 0, 1 },
    { "sample_MONOCHROME1_u12_shift_1f.dcm", "MONOCHROME1", 16, 12, 15, 0, 1, 0, 1 },
    { "sample_MONOCHROME1_s12_shift_1f.dcm", "MONOCHROME1", 16, 12, 15, 1, 1, 0, 1 },

    // ЦВЕТНЫЕ ФОРМАТЫ (2 фрейма)
    { "sample_RGB_888_2f.dcm", "RGB", 8, 8, 7, 0, 3, 0, 2 },
    { "sample_PALETTE_COLOR_2f.dcm", "PALETTE COLOR", 8, 8, 7, 0, 1, 0, 2 },

    // ЦВЕТНЫЕ ФОРМАТЫ: YBR_FULL (1 и 2 фрейма)
    { "sample_YBR_FULL_888_1f.dcm", "YBR_FULL", 8, 8, 7, 0, 3, 0, 1 },
    { "sample_YBR_FULL_888_2f.dcm", "YBR_FULL", 8, 8, 7, 0, 3, 0, 2 }
};

// Вектор целевых синтаксисов
const std::vector<E_TransferSyntax> target_xfers = { EXS_JPEG2000LosslessOnly,
    EXS_JPEG2000,
    EXS_HighThroughputJPEG2000LosslessOnly,
    EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly,
    EXS_HighThroughputJPEG2000 };
}

OFTEST(dcmjp2k_codec)
{
    Uint16 opt_fragmentSize = 0;
    OFBool opt_createOffsetTable = OFTrue;
    J2K_UIDCreation opt_uidcreation = EJ2KUC_default;
    OFBool opt_secondarycapture = OFFalse;

    // register global JPEG-2000 decompression codecs
    DJ2KDecoderRegistration::registerCodecs();

    // register global JPEG-2000 compression codecs
    DJ2KEncoderRegistration::registerCodecs(opt_fragmentSize, opt_createOffsetTable, opt_uidcreation, opt_secondarycapture);

    // create an object for automatic codec deregistration
    somi::scope_guard codecs_cleanup_guard(
        []()
        {
            DJ2KDecoderRegistration::cleanup();
            DJ2KEncoderRegistration::cleanup();
        });

    // make sure data dictionary is loaded
    if (!dcmDataDict.isDictionaryLoaded())
    {
        OFCHECK_FAIL("no data dictionary loaded, check environment variable: " DCM_DICT_ENVIRONMENT_VARIABLE);
        return;
    }

    // цикл тестирования качества кодирования/декодирования пикселей
    for (const auto& target_xfer : target_xfers)
    {
        OFStringView target_xfer_id = DcmXfer(target_xfer).getXferID();

        for (const auto& config : target_files)
        {
            if (config.photometricInterpretation == "PALETTE COLOR")
            {
                // по умолчанию кодек работает в режиме paletteColorTransform = EJ2PC_auto
                // в логике данного теста сравнения пикселей это можно сделать
                // только для JPEG2000LosslessOnly
                if (target_xfer != EXS_JPEG2000LosslessOnly)
                    continue;
            }

            std::unique_ptr<DcmFileFormat> src_dff;

            // 1. запрашиваем тестовые данные согласно спецификации
            OFCondition cond = create_dicom_file(config, src_dff);
            if (cond.bad())
            {
                OFCHECK_FAIL("create test data: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // 0. Сохраняем исходные пиксели для сравнения
            DcmDataset* src_dataset = src_dff->getDataset();
            cond = src_dataset->chooseRepresentation(EXS_LittleEndianExplicit, nullptr);
            if (cond.bad())
            {
                OFCHECK_FAIL("convert data to LEX: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            DcmElement* pixData = NULL;
            cond = src_dataset->findAndGetElement(DCM_PixelData, pixData);
            if (cond.bad())
            {
                OFCHECK_FAIL("get pixel data: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            unsigned long originalSize = pixData->getLength();
            if (originalSize < 2)
            {
                OFCHECK_FAIL("get pixel data: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            Uint8* originalPixels = nullptr;
            cond = pixData->getUint8Array(originalPixels);
            if (cond.bad())
            {
                OFCHECK_FAIL("get pixel data: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // клонируем исходные данные
            std::unique_ptr<DcmFileFormat> dst_dff = std::make_unique<DcmFileFormat>(*src_dff);
            DcmDataset* dst_dataset = dst_dff->getDataset();

            double compressionRatio = 1.0;
            OFBool losslessProcess = OFTrue;
            if (target_xfer == EXS_JPEG2000 || target_xfer == EXS_HighThroughputJPEG2000)
            {
                compressionRatio = 0.2;
                losslessProcess = OFFalse;
            }

            // параметры для JPEG-2000 lossless, LRCP progression order, raw J2K/J2C Codestream
            DJ2KRepresentationParameter params(compressionRatio, losslessProcess, EJ2O_progression_auto, EJ2O_format_j2k);

            // 2. заказываем исходные данные представленные в виде 1.2.840.10008.1.2.4.90
            cond = dst_dataset->chooseRepresentation(target_xfer, &params);
            if (cond.bad())
            {
                OFCHECK_FAIL("compress pixels to JPEG-2000: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // 3. Проверяем, что Transfer Syntax изменился
            E_TransferSyntax xfer = dst_dataset->getCurrentXfer();
            if (xfer != target_xfer)
            {
                OFCHECK_FAIL("validate JPEG-2000 transfer syntax: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // 4. Декодируем обратно в Uncompressed
            cond = dst_dataset->chooseRepresentation(EXS_LittleEndianExplicit, &params);
            if (cond.bad())
            {
                OFCHECK_FAIL("decompress pixels from JPEG-2000: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // 5. Проверяем, что Transfer Syntax вернулся в исходный
            if (dst_dataset->getCurrentXfer() != EXS_LittleEndianExplicit)
            {
                OFCHECK_FAIL("validate decompressed transfer syntax: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            // 6. сравниваем массивы пикселей с учетом того что исходные данные могут быть
            //    сдвинуты битово а декодированные всегда располагаются начиная с 0-го бита
            cond = dst_dataset->findAndGetElement(DCM_PixelData, pixData);
            if (cond.bad())
            {
                OFCHECK_FAIL("get decompressed pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            unsigned long decodedSize = pixData->getLength();
            if (decodedSize == 0)
            {
                OFCHECK_FAIL("validate size of decompressed pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            Uint8* decodedPixels = nullptr;
            cond = pixData->getUint8Array(decodedPixels);
            if (cond.bad())
            {
                OFCHECK_FAIL("get decompressed pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }
            if (originalSize != decodedSize)
            {
                OFCHECK_FAIL("compare size of original (" + std::to_string(originalSize) + ") and decompressed ("
                    + std::to_string(decodedSize) + ") pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                continue;
            }

            switch (config.bitsAllocated)
            {
                case 8:
                    if (target_xfer == EXS_JPEG2000 || target_xfer == EXS_HighThroughputJPEG2000)
                    {
                        std::optional<double> psnr;

                        try
                        {
                            // для алгоритмов с потерей качества вычисляем пиковое отношение сигнала к шуму (PSNR)
                            if (config.pixelRepresentation == 0)
                            {
                                psnr = somi::test::calculate_psnr_normalized<uint8_t>(
                                    std::span(reinterpret_cast<const uint8_t*>(originalPixels), originalSize),
                                    std::span(reinterpret_cast<const uint8_t*>(decodedPixels), decodedSize),
                                    config.bitsStored,
                                    config.highBit + 1 - config.bitsStored,
                                    0);
                            }
                            else
                            {
                                psnr = somi::test::calculate_psnr_normalized<int8_t>(
                                    std::span(reinterpret_cast<const int8_t*>(originalPixels), originalSize),
                                    std::span(reinterpret_cast<const int8_t*>(decodedPixels), decodedSize),
                                    config.bitsStored,
                                    config.highBit + 1 - config.bitsStored,
                                    0);
                            }
                        }
                        catch (const std::exception& e)
                        {
                            OFCHECK_FAIL("calculate PSNR: " + OFString(target_xfer_id) + ", " + config.filename + ", " + e.what());
                            continue;
                        }

                        double critical_threshold = 28.0 + 6.02 * (config.bitsStored - 8);
                        if (psnr.has_value() && psnr < critical_threshold)
                        {
                            // критическое падение качества
                            OFCHECK_FAIL("PSNR for original and decompressed pixels is " + std::to_string(psnr.value()) + " < "
                                + std::to_string(critical_threshold) + ": " + OFString(target_xfer_id) + ", " + config.filename);
                            continue;
                        }
                    }
                    else
                    {
                        int cmpResult = somi::test::bit_memcmp<uint8_t>(
                            std::span(reinterpret_cast<const uint8_t*>(originalPixels), originalSize),
                            std::span(reinterpret_cast<const uint8_t*>(decodedPixels), decodedSize),
                            config.bitsStored,
                            config.highBit + 1 - config.bitsStored,
                            0);
                        if (cmpResult != 0)
                        {
                            OFCHECK_FAIL(
                                "compare original and decompressed pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                            continue;
                        }
                    }
                    break;
                case 16:
                    if (target_xfer == EXS_JPEG2000 || target_xfer == EXS_HighThroughputJPEG2000)
                    {
                        std::optional<double> psnr;
                        try
                        {
                            // для алгоритмов с потерей качества вычисляем пиковое отношение сигнала к шуму (PSNR)
                            if (config.pixelRepresentation == 0)
                            {
                                psnr = somi::test::calculate_psnr_normalized<uint16_t>(
                                    std::span(reinterpret_cast<const uint16_t*>(originalPixels), originalSize / 2),
                                    std::span(reinterpret_cast<const uint16_t*>(decodedPixels), decodedSize / 2),
                                    config.bitsStored,
                                    config.highBit + 1 - config.bitsStored,
                                    0);
                            }
                            else
                            {
                                psnr = somi::test::calculate_psnr_normalized<int16_t>(
                                    std::span(reinterpret_cast<const int16_t*>(originalPixels), originalSize / 2),
                                    std::span(reinterpret_cast<const int16_t*>(decodedPixels), decodedSize / 2),
                                    config.bitsStored,
                                    config.highBit + 1 - config.bitsStored,
                                    0);
                            }
                        }
                        catch (const std::exception& e)
                        {
                            OFCHECK_FAIL("calculate PSNR: " + OFString(target_xfer_id) + ", " + config.filename + ", " + e.what());
                            continue;
                        }

                        double critical_threshold = 28.0 + 6.02 * (config.bitsStored - 8);
                        if (psnr.has_value() && psnr < critical_threshold)
                        {
                            // критическое падение качества
                            OFCHECK_FAIL("PSNR for original and decompressed pixels is " + std::to_string(psnr.value()) + " < "
                                + std::to_string(critical_threshold) + ": " + OFString(target_xfer_id) + ", " + config.filename);
                            continue;
                        }
                    }
                    else
                    {
                        int cmpResult = somi::test::bit_memcmp<uint16_t>(
                            std::span(reinterpret_cast<const uint16_t*>(originalPixels), originalSize >> 1),
                            std::span(reinterpret_cast<const uint16_t*>(decodedPixels), decodedSize >> 1),
                            config.bitsStored,
                            config.highBit + 1 - config.bitsStored,
                            0);
                        if (cmpResult != 0)
                        {
                            OFCHECK_FAIL(
                                "compare original and decompressed pixels: " + OFString(target_xfer_id) + ", " + config.filename);
                            continue;
                        }
                    }
                    break;
                default:
                    OFCHECK_FAIL("invalid config.bitsAllocated");
                    break;
            }
        }
    }
}
