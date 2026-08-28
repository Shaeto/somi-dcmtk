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

#ifndef SOMI_DCMTK_DJ2KENCABS_H
#define SOMI_DCMTK_DJ2LENCABS_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dctypes.h"
#include "dcmtk/dcmimgle/diutils.h" /* for EP_Interpretation */
#include "dcmtk/dcmjpeg/djutils.h"  /* for enums */

/** abstract base class for compression classes.
 */
class DJ2KEncoder
{
public:
    /// default constructor
    DJ2KEncoder()
    {
    }

    /// destructor
    virtual ~DJ2KEncoder()
    {
    }

    /** single frame compression routine for 8..16-bit raw pixel data.
     *  @param columns columns of frame
     *  @param rows rows of frame
     *  @param interpr photometric interpretation of input frame
     *  @param samplesPerPixel samples per pixel of input frame
     *  @param image_buffer pointer to frame buffer
     *  @param to compressed frame returned in this parameter upon success
     *  @param length length of compressed frame (in bytes) returned in this parameter
     *    upon success; length guaranteed to be always even.
     *  @return EC_Normal if successful, an error code otherwise.
     */
    virtual OFCondition encode(Uint16 columns,
        Uint16 rows,
        EP_Interpretation interpr,
        Uint16 samplesPerPixel,
        Uint16 bitsPerSample,
        OFBool signedSample,
        OFBool jp2Fmt,
        Uint16* image_buffer,
        Uint8*& to,
        FILE* toFile,
        Uint32& length)
        = 0;

    /** returns the number of bytes per sample that will be expected when encoding.
     */
    virtual Uint16 bytesPerSample() const = 0;

    /** returns the number of bits per sample that will be expected when encoding.
     */
    virtual Uint16 bitsPerSample() const = 0;
};

#endif