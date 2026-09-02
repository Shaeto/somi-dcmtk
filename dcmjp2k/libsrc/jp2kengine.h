/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Copyright 2026 Evgeny Sabelskiy <evgeny.sabelskiy@yandex.ru>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 * ---
 * This file is based on source code from DCMTK (DICOM Toolkit),
 * Copyright (C) 1994-2026, OFFIS e.V. All rights reserved.
 */

#ifndef SOMI_DCMTK_JP2KENGINE_H
#define SOMI_DCMTK_JP2KENGINE_H

#include "dcmtk/ofstd/ofstdinc.h"
#include "dcmtk/ofstd/oftypes.h"
#include "dcmtk/ofstd/ofcond.h"
#include "dcmtk/dcmdata/dcerror.h"

#include <cstddef>
#include <variant>
#include <span>

namespace somi
{

// инициализация JPEG-2000 кодека
// вызывается перед использованием jp2kEncodeBuffer/jp2kDecodeBuffer
void jp2kInitialize();

// освобождение ресурсов JPEG-2000 кодека
void jp2kDeInitialize();

enum class jp2kEncodeBufferFmt
{
    j2k,
    jp2,
    htj2k
};

enum class DataLayout
{
    Interleaved,  // RGBRGBRGB...
    Planar        // RRR...GGG...BBB...
};

OFCondition jp2kEncodeBuffer(size_t width,
    size_t height,
    uint8_t numComps,
    const void** compsData,
    uint8_t bitsPerSample,
    bool signedSample,
    DataLayout planarConfig,
    jp2kEncodeBufferFmt fmt,
    /*
        true - reversible (lossless) wavelet transformation, no quantization or code stream truncation
        false - irreversible wavelet transformation with code stream truncation
    */
    bool losslessProcess,
    /*
       This option specifies the compression ratio for lossy compression.
       The default ratio of 0.2 means that the image will be compressed
       to 20% of the original size. The original size is caculated based
       on Bits Stored, not Bits Allocated (i.e. may be smaller than the
       size of the raw Pixel Data element)
    */
    double compressionRatio,
    std::ostream& output);

OFCondition jp2kDecodeBuffer(std::istream& code_stream,
    std::span<Uint8> outBuffer,
    bool force_rgb,
    bool planar,
    int& jpgWidth,
    int& jpgHeight,
    int& jpgNumComponents,
    int& jpgDepth,
    bool& jpgSigned);

}  // namespace somi

#endif  // SOMI_DCMTK_JP2KENGINE_H