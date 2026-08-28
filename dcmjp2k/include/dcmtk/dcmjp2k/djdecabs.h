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

#ifndef SOMI_DCMTK_DJ2KDECABS_H
#define SOMI_DCMTK_DJ2KDECABS_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dctypes.h"
#include "dcmtk/dcmjpeg/djutils.h"  /* for enums */
#include "dcmtk/dcmimgle/diutils.h" /* for EP_Interpretation */

/** abstract base class for decompression classes.
 *  Implementations of this class must support suspended decompression
 *  in which compressed data for one frame is fed block by block
 *  into the decompression routine, see description below.
 */
class DJ2KDecoder
{
public:
    /// default constructor
    DJ2KDecoder()
    {
    }

    /// destructor
    virtual ~DJ2KDecoder()
    {
    }

    /** initializes internal object structures.
     *  Must be called before a new frame is decompressed.
     *  @return EC_Normal if successful, an error code otherwise
     */
    virtual OFCondition init() = 0;

    /** suspended decompression routine. Decompresses a JPEG frame
     *  until finished or out of data. Can be called with new data
     *  until a frame is complete.
     *  @param compressedFrameBuffer pointer to compressed input data, must not be NULL
     *  @param compressedFrameBufferSize size of buffer, in bytes
     *  @param uncompressedFrameBuffer pointer to uncompressed output data, must not be NULL.
     *     This buffer must not change between multiple decode() calls for a single frame.
     *  @param uncompressedFrameBufferSize size of buffer, in words???
     *     Buffer must be large enough to contain a complete frame.
     *  @param isSigned OFTrue, if uncompressed pixel data is signed, OFFalse otherwise
     *  @return EC_Normal if successful, EC_Suspend if more data is needed, an error code otherwise.
     */
    virtual OFCondition decode(Uint8* compressedFrameBuffer,
        Uint32 compressedFrameBufferSize,
        Uint8* uncompressedFrameBuffer,
        Uint32 uncompressedFrameBufferSize,
        OFBool isSigned)
        = 0;

    /** returns the number of bytes per sample that will be written when decoding.
     */
    virtual Uint16 bytesPerSample() const = 0;

    /** after successful compression,
     *  returns the color model of the decompressed image
     */
    virtual EP_Interpretation getDecompressedColorModel() const = 0;
};

#endif