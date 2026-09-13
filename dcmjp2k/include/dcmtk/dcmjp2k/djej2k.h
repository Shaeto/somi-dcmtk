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