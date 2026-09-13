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

#ifndef SOMI_DCMTK_DJDECJ2KLOL_H
#define SOMI_DCMTK_DJDECJ2KLOL_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djcodecd.h" /* for class DJ2KCodecDecoder */

/** Decoder class for JPEG-2000 Lossless
 */
class DJDecoderJ2KLossless : public DJ2KCodecDecoder
{
public:
    /// default constructor
    DJDecoderJ2KLossless();

    /// destructor
    virtual ~DJDecoderJ2KLossless();

    /** returns the transfer syntax that this particular codec
     *  is able to encode and decode.
     *  @return supported transfer syntax
     */
    virtual E_TransferSyntax supportedTransferSyntax() const;

private:
    /** creates an instance of the compression library to be used for decoding.
     *  @param toRepParam representation parameter passed to decode()
     *  @param cp codec parameter passed to decode()
     *  @param bitsPerSample bits per sample for the image data
     *  @param isYBR flag indicating whether DICOM photometric interpretation is YCbCr
     *  @return pointer to newly allocated decoder object
     */
    virtual DJ2KDecoder* createDecoderInstance(
        const DcmRepresentationParameter* toRepParam, const DJ2KCodecParameter* cp, Uint8 bitsPerSample, OFBool isYBR) const;
};

#endif