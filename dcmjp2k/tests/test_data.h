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

}  // namespace test
}  // namespace somi

#endif  // SOMI_DCMTK_JP2K_TEST_DATA_H
