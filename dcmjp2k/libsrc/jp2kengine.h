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
#include "dcmtk/dcmimgle/diutils.h"

#include <cstddef>
#include <functional>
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

OFCondition jp2kEncodeBuffer(unsigned int width,
    unsigned int height,
    uint8_t prec,
    bool sgnd,
    uint8_t bytesPerSample,
    EP_Interpretation colorModel,
    const std::vector<std::span<const std::byte>>& comps,
    jp2kEncodeBufferFmt fmt,
    J2K_Progression progressionOrder,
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

/* декомпрессор
 * @param code_stream - поток входных JPEG-2000 данных
 * @param colorModel - предполагаемая фотометрическая модель из DICOM
 * @param bytesPerSample - требуемый размер единицы данных компонент в байтах
 * @param dataLayout - требуемая модель размещения компонентов
 * @param fnOutput.out_colorModel - фотометрическая модель результата
 * @param fnOutput.out_width - ширина картинки результата
 * @param fnOutput.out_height - высота картинки результата
 * @param fnOutput.out_num_comps - количество компонент результата
 * @param fnOutput.out_prec - глубина данных результата
 * @param fnOutput.out_sgnd - true если данные результата знаковые
 * @param fnOutput.out_buffer - буфер для размещения результата
 */
OFCondition jp2kDecodeBuffer(std::istream& code_stream,
    EP_Interpretation colorModel,
    unsigned int bytesPerSample,
    DataLayout dataLayout,
    const std::function<OFCondition(EP_Interpretation out_colorModel,
        unsigned int out_width,
        unsigned int out_height,
        unsigned int out_num_comps,
        unsigned int out_prec,
        bool out_sgnd,
        std::span<std::byte>& outBuffer)>& fnOutput);

}  // namespace somi

#endif  // SOMI_DCMTK_JP2KENGINE_H