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

#include <math.h>
#include <grok.h>

#include "jp2kengine.h"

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

OFCondition jp2kDecodeBuffer(Uint8* compressedFrameBuffer,
    Uint32 compressedFrameBufferSize,
    Uint8* uncompressedFrameBuffer,
    Uint32 uncompressedFrameBufferSize,
    OFString& decompressedColorModel)
{
    if (compressedFrameBuffer == NULL || uncompressedFrameBuffer == NULL)
        return EC_IllegalCall;

    // compressed image header info
    grk_header_info headerInfo = {};
    // headerInfo.color_space = colourSpace;

    // uncomment to force to sRGB
    // headerInfo.force_rgb = true;

    grk_stream_params decCompressedStream = {};
    decCompressedStream.buf = compressedFrameBuffer;
    decCompressedStream.buf_len = compressedFrameBufferSize;

    grk_decompress_parameters decompressParams = {};

    // 1. decompress
    grk_object* codec = grk_decompress_init(&decCompressedStream, &decompressParams);
    if (!grk_decompress_read_header(codec, &headerInfo))
    {
        if (codec)
            grk_object_unref(codec);
        return EC_J2KInvalidCompressedData;
    }
    bool rc = grk_decompress(codec, nullptr);
    grk_object_unref(codec);
    if (!rc)
    {
        return EC_J2KInvalidCompressedData;
    }

    return EC_Normal;
}
