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