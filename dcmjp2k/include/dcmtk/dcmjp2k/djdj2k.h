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

#ifndef SOMI_DCMTK_DJDJ2K_H
#define SOMI_DCMTK_DJDJ2K_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djdecabs.h" /* for class DJ2KDecoder */

class DJ2KCodecParameter;

/** this class encapsulates the decompression routines of the
 *  JPEG-2000 library.
 */
class DJDecompressJ2K : public DJ2KDecoder
{
public:
    /** constructor
     *  @param cp codec parameters
     *  @param isYBR flag indicating if DICOM photometric interpretation is YCbCr
     */
    DJDecompressJ2K(const DJ2KCodecParameter& cp, OFBool isYBR);

    /// destructor
    virtual ~DJDecompressJ2K();

    /** initializes internal object structures.
     *  Must be called before a new frame is decompressed.
     *  @return EC_Normal if successful, an error code otherwise
     */
    virtual OFCondition init();

    /** suspended decompression routine. Decompresses a JPEG frame
     *  until finished or out of data. Can be called with new data
     *  until a frame is complete.
     *  @param compressedFrameBuffer pointer to compressed input data, must not be NULL
     *  @param compressedFrameBufferSize size of buffer, in bytes
     *  @param uncompressedFrameBuffer pointer to uncompressed output data, must not be NULL.
     *     This buffer must not change between multiple decode() calls for a single frame.
     *  @param uncompressedFrameBufferSize size of buffer, in bytes (!)
     *     Buffer must be large enough to contain a complete frame.
     *  @param isSigned OFTrue, if uncompressed pixel data is signed, OFFalse otherwise
     *  @return EC_Normal if successful, EC_Suspend if more data is needed, an error code otherwise.
     */
    virtual OFCondition decode(Uint8* compressedFrameBuffer,
        Uint32 compressedFrameBufferSize,
        Uint8* uncompressedFrameBuffer,
        Uint32 uncompressedFrameBufferSize,
        OFBool isSigned);

    /** returns the number of bytes per sample that will be written when decoding.
     */
    virtual Uint16 bytesPerSample() const
    {
        return bps;
    }

    /** after successful compression,
     *  returns the color model of the decompressed image
     */
    virtual EP_Interpretation getDecompressedColorModel() const
    {
        return decompressedColorModel;
    }

    /** callback function used to report warning messages and the like.
     *  Should not be called by user code directly.
     */
    virtual void outputMessage() const;

private:
    /// private undefined copy constructor
    DJDecompressJ2K(const DJDecompressJ2K&);

    /// private undefined copy assignment operator
    DJDecompressJ2K& operator=(const DJDecompressJ2K&);

    /// cleans up cinfo structure, called from destructor and error handlers
    void cleanup();

    /// codec parameters
    const DJ2KCodecParameter* cparam;

    /// position of last suspend
    int suspension;

    /// temporary storage for row buffer during suspension
    void* jsampBuffer;

    /// Flag indicating if DICOM photometric interpretation is YCbCr
    OFBool dicomPhotometricInterpretationIsYCbCr;

    /// color model after decompression
    EP_Interpretation decompressedColorModel;

    /// number of bytes per sample
    Uint16 bps;
};

#endif