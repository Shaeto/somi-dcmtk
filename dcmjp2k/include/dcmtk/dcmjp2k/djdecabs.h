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