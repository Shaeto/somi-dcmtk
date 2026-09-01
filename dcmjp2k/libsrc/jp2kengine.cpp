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

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofconsol.h"
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmimgle/diutils.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h" /* for class DicomImage */

#include "dcmtk/dcmjp2k/invocable.h" /* for somi::scope_guard */

#include <math.h>
#include <grok.h>

#include "jp2kengine.h"

#include <concepts>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <atomic>

namespace somi
{

std::atomic<int> init_reference_count{ 0 };

void jp2kInitialize()
{
    int previous_count = init_reference_count.fetch_add(1);

    if (previous_count == 0)
    {
        uint8_t numThreads = 0;
        grk_initialize(nullptr, numThreads, nullptr);
    }
}

// освобождение ресурсов JPEG-2000 кодека
void jp2kDeInitialize()
{
    int previous_count = init_reference_count.fetch_sub(1);
    if (previous_count == 1)
    {
        grk_deinitialize();
    }
    else if (previous_count <= 0)
    {
        init_reference_count.store(0);
    }
}

/**
 * @struct WriteCallbackInfo
 * @brief used by write callbacks to get information about stream
 *
 */
struct WriteCallbackInfo
{
    explicit WriteCallbackInfo(grk_stream_params* streamParams)
    : streamParams_(streamParams)
    , data_(nullptr)
    , dataLen_(0)
    , offset_(0)
    {
    }
    grk_stream_params* streamParams_;
    uint8_t* data_;
    size_t dataLen_;
    size_t offset_;
};

/**
 * @brief stream write callback
 *
 * @param buffer //buffer of data to write
 * @param numBytes  // number of bytes to write
 * @param user_data  // user data
 * @return size_t // number of bytes written
 */
size_t stream_write_fn(const uint8_t* buffer, size_t numBytes, void* user_data)
{
    auto sinfo = (WriteCallbackInfo*) user_data;
    if (sinfo->offset_ + numBytes <= sinfo->dataLen_)
        memcpy(sinfo->data_ + sinfo->offset_, buffer, numBytes);

    return numBytes;
}

/**
 * @brief stream seek callback
 *
 * @param offset //offset to seek to
 * @param user_data  // user dat
 * @return true if seek successful, otherwise false
 */
bool stream_seek_fn(uint64_t offset, void* user_data)
{
    auto sinfo = (WriteCallbackInfo*) user_data;
    if (offset <= sinfo->dataLen_)
        sinfo->offset_ = offset;
    else
        sinfo->offset_ = sinfo->dataLen_;

    return true;
}

OFCondition jp2kEncodeBuffer(unsigned long columns,
    unsigned long rows,
    Uint16 samplesPerPixel,
    Uint16 bitsPerSample,
    OFBool signedSample,
    Uint16 imagePlanarConfiguration,
    jp2kEncodeBufferFmt fmt,
    const void** planes,
    Uint8*& to,
    STD_NAMESPACE ostream* toStream,
    Uint32& length,
    OFBool losslessProcess,
    double compressionRatio)
{
    const auto colourSpace = samplesPerPixel == 3 ? GRK_CLRSPC_SRGB : GRK_CLRSPC_GRAY;

    // initialize compress parameters
    grk_cparameters compressParams;
    grk_compress_set_default_params(&compressParams);

    switch (fmt)
    {
        case jp2kEncodeBufferFmt::j2k:
            compressParams.cod_format = GRK_FMT_J2K;
            break;
        case jp2kEncodeBufferFmt::jp2:
            compressParams.cod_format = GRK_FMT_JP2;
            break;
        case jp2kEncodeBufferFmt::htj2k:
            compressParams.cod_format = GRK_FMT_JP2;
            compressParams.cblk_sty = GRK_CBLKSTY_HT_MIXED;
            break;
    }
    compressParams.irreversible = false;  // Enable reversible (lossless) compression

    grk_stream_params outputStreamParams = {};
    WriteCallbackInfo writeCallbackInfo(&outputStreamParams);

    std::unique_ptr<uint8_t[]> data;
    size_t bufLen = (size_t) samplesPerPixel * ((bitsPerSample + 7) / 8) * columns * rows;
    data = std::make_unique<uint8_t[]>(bufLen);

    outputStreamParams.seek_fn = stream_seek_fn;
    outputStreamParams.write_fn = stream_write_fn;
    outputStreamParams.user_data = &writeCallbackInfo;
    writeCallbackInfo.data_ = data.get();
    writeCallbackInfo.dataLen_ = bufLen;

    // 3. create image that will be passed to encoder
    auto components = std::make_unique<grk_image_comp[]>(samplesPerPixel);
    for (uint32_t i = 0; i < samplesPerPixel; ++i)
    {
        auto c = &components[i];
        *c = {};
        c->w = columns;
        c->h = rows;
        c->prec = bitsPerSample;
        c->sgnd = signedSample;
    }
    auto encInputImage = grk_image_new(samplesPerPixel, components.get(), colourSpace, true);

    return EC_NotYetImplemented;
}

static size_t code_stream_read(uint8_t* buffer, size_t numBytes, void* user_data)
{
    std::istream* strm = static_cast<std::istream*>(user_data);
    if (strm == nullptr)
        return 0;
    try
    {
        strm->read(reinterpret_cast<char*>(buffer), numBytes);
        if (strm->bad())
            return 0;
    }
    catch (const std::exception&)
    {
        return 0;
    }
    return strm->gcount();
}

static bool code_stream_seek(uint64_t offset, void* user_data)
{
    std::istream* strm = static_cast<std::istream*>(user_data);
    if (strm == nullptr)
        return false;
    if (offset > static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max()))
        return false;
    try
    {
        strm->seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (strm->bad())
            return false;
    }
    catch (const std::exception&)
    {
        return false;
    }
    return true;
}

enum class OutputLayout
{
    Interleaved,  // RGBRGBRGB...
    Planar        // RRR...GGG...BBB...
};

template<typename T>
concept ValidIntegerOutput = std::integral<T> && (sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4);

/**
 * @brief объединения компонентов gtk_image в результирующий буфер
 */
template<typename I, ValidIntegerOutput O>
void merge_grk_components(const grk_image* image, std::span<O> outBuffer, uint32_t outW, uint32_t outH, OutputLayout layout)
{
    if (!image || !image->comps || (image->numcomps != 1 && image->numcomps != 2 && image->numcomps != 3))
    {
        throw std::invalid_argument("Grok image must have exactly 1, 2 or 3 components.");
    }

    const uint32_t numComps = image->numcomps;
    const size_t planeSize = static_cast<size_t>(outW) * outH;

    const size_t requiredSize = planeSize * numComps;
    if (outBuffer.size() < requiredSize)
    {
        throw std::out_of_range("Output buffer is too small.");
    }

    bool fillRequired = false;
    for (uint32_t c = 0; c < numComps; ++c)
    {
        const auto& comp = image->comps[c];
        if (comp.w != outW || comp.h != outH)
        {
            fillRequired = true;
            break;
        }
    }

    // Инициализация нулями (для пустот в неполных компонентах)
    if (fillRequired)
    {
        std::fill(outBuffer.begin(), outBuffer.end(), O{ 0 });
    }

    // Шаг записи результирующего элемента: для Planar плоскости идут подряд,
    // для Interleaved компоненты чередуются внутри пикселя.
    const size_t dstStep = (layout == OutputLayout::Planar) ? 1 : numComps;

    // Когда I и O совпадают по размеру, приведение типов тождественно,
    // и строки можно копировать поблочно через memcpy вместо поэлементного цикла.
    constexpr bool identityCast = sizeof(I) == sizeof(O);

    for (uint32_t c = 0; c < numComps; ++c)
    {
        const auto& comp = image->comps[c];
        const I* srcBase = reinterpret_cast<const I*>(comp.data);
        if (!srcBase)
            continue;

        // База назначения для компонента с учётом смещения x0/y0 внутри кадра.
        const size_t destBase = (layout == OutputLayout::Planar)
            ? static_cast<size_t>(c) * planeSize + comp.x0 + static_cast<size_t>(comp.y0) * outW
            : static_cast<size_t>(c) + (comp.x0 + static_cast<size_t>(comp.y0) * outW) * numComps;

        for (uint32_t y = 0; y < comp.h; ++y)
        {
            const I* rowSrc = srcBase + static_cast<size_t>(y) * comp.stride;
            O* rowDst = outBuffer.data() + destBase
                + static_cast<size_t>(y) * outW * ((layout == OutputLayout::Planar) ? 1 : numComps);

            if constexpr (identityCast)
            {
                if (layout == OutputLayout::Planar)
                {
                    // Полностью непрерывная строка — копируем одним блоком.
                    std::memcpy(rowDst, rowSrc, static_cast<size_t>(comp.w) * sizeof(I));
                    continue;
                }
            }

            // Interleaved либо ненулевой сдвиг разрядности — поэлементно.
            O* dst = rowDst;
            for (uint32_t x = 0; x < comp.w; ++x)
            {
                *dst = static_cast<O>(rowSrc[x]);
                dst += dstStep;
            }
        }
    }
}

OFCondition jp2kDecodeBuffer(std::istream& code_stream,
    std::span<Uint8> outBuffer,
    bool force_rgb,
    bool planar,
    int& jpgWidth,
    int& jpgHeight,
    int& jpgNumComponents,
    int& jpgDepth,
    bool& jpgSigned)
{
    if (outBuffer.data() == nullptr || outBuffer.empty())
        return EC_IllegalCall;

    // compressed image header info
    grk_header_info headerInfo = {};
    // headerInfo.color_space = colourSpace;

    // uncomment to force to sRGB
    // headerInfo.force_rgb = true;

    grk_stream_params decCompressedStream = {};
    decCompressedStream.read_fn = code_stream_read;
    decCompressedStream.seek_fn = code_stream_seek;
    decCompressedStream.user_data = static_cast<void*>(&code_stream);
    code_stream.seekg(0, std::ios::end);
    auto end_pos = code_stream.tellg();
    decCompressedStream.stream_len = end_pos;

    grk_decompress_parameters decompressParams = {};
    decompressParams.force_rgb = force_rgb;

    grk_object* codec = grk_decompress_init(&decCompressedStream, &decompressParams);
    if (!codec)
    {
        return EC_J2KInvalidCompressedData;
    }

    somi::scope_guard codec_guard(
        [&codec]()
        {
            if (codec)
                grk_object_unref(codec);
        });

    if (!grk_decompress_read_header(codec, &headerInfo))
    {
        return EC_J2KInvalidCompressedData;
    }

    jpgNumComponents = headerInfo.header_image.numcomps;
    jpgWidth = headerInfo.header_image.comps[0].w;
    jpgHeight = headerInfo.header_image.comps[0].h;
    jpgDepth = headerInfo.header_image.comps[0].prec;
    jpgSigned = headerInfo.header_image.comps[0].sgnd;

    // запрещаем работать с JPEG-2000 имеющем
    for (auto c = 1; c < jpgNumComponents; ++c)
    {
        jpgWidth = std::max(jpgWidth, static_cast<int>(headerInfo.header_image.comps[c].w));
        jpgHeight = std::max(jpgHeight, static_cast<int>(headerInfo.header_image.comps[c].h));
        jpgDepth = std::max(jpgDepth, static_cast<int>(headerInfo.header_image.comps[c].prec));
        if (!jpgSigned)
            jpgSigned = headerInfo.header_image.comps[c].sgnd;
    }
    if (force_rgb)
    {
        // sRGB всегда беззнаковый
        jpgSigned = false;
    }

    // перед началом декомпрессии проверяем что результирующий массив выравнен на размер пикселя
    // остальное проверит merge_grk_components
    const size_t byteSize = static_cast<size_t>((jpgDepth + 7) / 8);
    if (jpgDepth == 0 || (outBuffer.size() % byteSize) != 0)
        return EC_J2KInvalidCompressedData;

    bool rc = grk_decompress(codec, nullptr);
    if (!rc)
    {
        return EC_J2KInvalidCompressedData;
    }
    grk_image* image = grk_decompress_get_image(codec);
    if (image == nullptr)
    {
        return EC_InternalError;
    }

    try
    {
        OutputLayout comp_layout = planar ? OutputLayout::Planar : OutputLayout::Interleaved;

        switch (image->comps[0].data_type)
        {
            case GRK_INT_8:
            {
                if (byteSize <= 1)
                    merge_grk_components<int8_t, Uint8>(image, outBuffer, jpgWidth, jpgHeight, comp_layout);
                else if (byteSize == 2)
                    merge_grk_components<int8_t, Uint16>(image,
                        std::span<Uint16>(reinterpret_cast<Uint16*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint16)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
                else
                    merge_grk_components<int8_t, Uint32>(image,
                        std::span<Uint32>(reinterpret_cast<Uint32*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint32)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
            }
            break;
            case GRK_INT_16:
            {
                if (byteSize <= 1)
                    merge_grk_components<int16_t, Uint8>(image, outBuffer, jpgWidth, jpgHeight, comp_layout);
                else if (byteSize == 2)
                    merge_grk_components<int16_t, Uint16>(image,
                        std::span<Uint16>(reinterpret_cast<Uint16*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint16)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
                else
                    merge_grk_components<int16_t, Uint32>(image,
                        std::span<Uint32>(reinterpret_cast<Uint32*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint32)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
            }
            break;
            case GRK_INT_32:
            {
                if (byteSize <= 1)
                    merge_grk_components<int32_t, Uint8>(image, outBuffer, jpgWidth, jpgHeight, comp_layout);
                else if (byteSize == 2)
                    merge_grk_components<int32_t, Uint16>(image,
                        std::span<Uint16>(reinterpret_cast<Uint16*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint16)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
                else
                    merge_grk_components<int32_t, Uint32>(image,
                        std::span<Uint32>(reinterpret_cast<Uint32*>(outBuffer.data()), outBuffer.size_bytes() / sizeof(Uint32)),
                        jpgWidth,
                        jpgHeight,
                        comp_layout);
            }
            break;
            default:
                return EC_J2KCodecUnsupportedValue;
                break;
        }
    }
    catch (const std::exception&)
    {
        return EC_J2KInvalidCompressedData;
    }

    return EC_Normal;
}

}  // namespace somi
