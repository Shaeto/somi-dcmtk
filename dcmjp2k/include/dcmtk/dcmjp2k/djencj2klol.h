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

#ifndef SOMI_DCMTK_DJENCJ2KLOL_H
#define SOMI_DCMTK_DJENCJ2KLOL_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djcodece.h" /* for class DJ2KCodecEncoder */

/** Encoder class for JPEG-2000 Lossless
 */
class DJEncoderJ2KLossless : public DJ2KCodecEncoder
{
public:
    /// default constructor
    DJEncoderJ2KLossless();

    /// destructor
    virtual ~DJEncoderJ2KLossless();

    /** returns the transfer syntax that this particular codec
     *  is able to encode and decode.
     *  @return supported transfer syntax
     */
    virtual E_TransferSyntax supportedTransferSyntax() const;

private:
    /** returns true if the transfer syntax supported by this
     *  codec is lossless.
     *  @return lossless flag
     */
    virtual OFBool isLosslessProcess() const;

    /** creates 'derivation description' string after encoding.
     *  @param toRepParam representation parameter passed to encode()
     *  @param cp codec parameter passed to encode()
     *  @param bitsPerSample bits per sample of the original image data prior to compression
     *  @param ratio image compression ratio. This is not the "quality factor"
     *    but the real effective ratio between compressed and uncompressed image,
     *    i. e. 30 means a 30:1 lossy compression.
     *  @param imageComments image comments returned in this
     *    parameter which is initially empty
     */
    virtual void createDerivationDescription(const DcmRepresentationParameter* toRepParam,
        const DJ2KCodecParameter* cp,
        double ratio,
        OFString& derivationDescription) const;

    /** creates an instance of the compression library to be used
     *  for encoding/decoding.
     *  @param toRepParam representation parameter passed to encode()
     *  @param cp codec parameter passed to encode()
     *  @param bitsPerSample bits per sample for the image data
     *  @return pointer to newly allocated codec object
     */
    virtual DJ2KEncoder* createEncoderInstance(
        const DcmRepresentationParameter* toRepParam, const DJ2KCodecParameter* cp, Uint8 bitsPerSample) const;
};

#endif