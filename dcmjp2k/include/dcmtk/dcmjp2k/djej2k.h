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

#ifndef SOMI_DCMTK_DJEJ2K_H
#define SOMI_DCMTK_DJEJ2K_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oflist.h"
#include "dcmtk/dcmjp2k/djencabs.h"

class DJ2KCodecParameter;

/** this class encapsulates the compression routines of the
 *  IJG JPEG library configured for 8 bits/sample.
 */
class DJCompressJ2K : public DJ2KEncoder
{
public:
    /** constructor for lossy JPEG
     *  @param cp codec parameters
     *  @param mode mode of operation
     *  @param quality compression quality
     */
    DJCompressJ2K(const DJ2KCodecParameter& cp, EJ_Mode mode, Uint8 quality, Uint8 bitsPerSample);

    /** constructor for lossless JPEG
     *  @param cp codec parameters
     *  @param prediction predictor
     *  @param ptrans point transform
     */
    DJCompressJ2K(const DJ2KCodecParameter& cp, EJ_Mode mode, int prediction, int ptrans, Uint8 bitsPerSample);

    /// destructor
    virtual ~DJCompressJ2K();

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
        Uint32& length);

    /** returns the number of bytes per sample that will be expected when encoding.
     */
    virtual Uint16 bytesPerSample() const;

    /** returns the number of bits per sample that will be expected when encoding.
     */
    virtual Uint16 bitsPerSample() const;

    virtual void outputMessage(void* arg) const;

private:
    /// private undefined copy constructor
    DJCompressJ2K(const DJCompressJ2K&);

    /// private undefined copy assignment operator
    DJCompressJ2K& operator=(const DJCompressJ2K&);

    /// cleans up pixelDataList, called from destructor and error handlers
    void cleanup();

    /// codec parameters
    const DJ2KCodecParameter* cparam;

    /// for lossy compression, defines compression quality factor
    Uint8 quality;

    /// for lossless compression, defines selection value
    int psv;

    /// for lossless compression, defines point transform
    int pt;

    /// enum for mode of operation (baseline, sequential, progressive etc.)
    EJ_Mode modeofOperation;

    int m_bitsPerSample;
};

#endif