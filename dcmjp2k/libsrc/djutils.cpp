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
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmdata/dcdeftag.h" /* for tag constants */
#include "dcmtk/dcmdata/dcitem.h"   /* for class DcmItem */
#include "dcmtk/dcmjp2k/dj2kutil.h"

OFLogger DCM_dcmjp2kGetLogger()
{
    // We don't just use a global variable, because constructors of globals are
    // executed in random order. This guarantees that the OFLogger is constructed
    // before first use.
    static OFLogger DCM_dcmjp2kLogger = OFLog::getLogger("dcmtk.dcmjp2k");
    return DCM_dcmjp2kLogger;
}

#define MAKE_DCMJP2K_ERROR(number, name, description)                             \
    makeOFConditionConst(ECC_##name, OFM_dcmjp2k, number, OF_error, description); \
    const OFCondition EC_##name(ECC_##name);

MAKE_DCMJP2K_ERROR(1, J2KUncompressedBufferTooSmall, "Uncompressed pixel data too short for uncompressed image");
MAKE_DCMJP2K_ERROR(2, J2KCompressedBufferTooSmall, "Allocated too small buffer for compressed image data");
MAKE_DCMJP2K_ERROR(3, J2KCodecUnsupportedImageType, "Codec does not support this JPEG-2000 image");
MAKE_DCMJP2K_ERROR(4, J2KCodecInvalidParameters, "Codec received invalid compression parameters");
MAKE_DCMJP2K_ERROR(5, J2KCodecUnsupportedValue, "Codec received unsupported compression parameters");
MAKE_DCMJP2K_ERROR(6, J2KInvalidCompressedData, "Invalid compressed image data");
MAKE_DCMJP2K_ERROR(
    7, J2KUnsupportedBitDepthForTransform, "Codec does not support the image's color transformation with this bit depth");
MAKE_DCMJP2K_ERROR(8, J2KUnsupportedColorTransform, "Codec does not support the image's color transformation");
MAKE_DCMJP2K_ERROR(9, J2KUnsupportedBitDepth, "Unsupported bit depth in JPEG-2000 transfer syntax");
MAKE_DCMJP2K_ERROR(10, J2KCannotComputeNumberOfFragments, "Cannot compute number of fragments for JPEG-2000 frame");
MAKE_DCMJP2K_ERROR(11, J2KImageDataMismatch, "Image data mismatch between DICOM header and JPEG-2000 bitstream");
MAKE_DCMJP2K_ERROR(12,
    J2KUnsupportedPhotometricInterpretation,
    "Unsupported photometric interpretation for near-lossless JPEG-2000 compression");
MAKE_DCMJP2K_ERROR(
    13, J2KUnsupportedPixelRepresentation, "Unsupported pixel representation for near-lossless JPEG-2000 compression");
MAKE_DCMJP2K_ERROR(14, J2KUnsupportedImageType, "Unsupported type of image for JPEG-2000 compression");
MAKE_DCMJP2K_ERROR(15, J2KTooMuchCompressedData, "Too much compressed data, trailing data after image");


void DCMJ2KInitLogMessaging()
{
    static int DCMJ2KInitLogMessagingInitialized = 0;

    if (!DCMJ2KInitLogMessagingInitialized)
    {
        DCMJ2KInitLogMessagingInitialized = 1;
    }
}

EP_Interpretation DcmJp2kHelper::getPhotometricInterpretation(DcmItem* item)
{
    if (item)
    {
        OFString photometric;
        if ((item->findAndGetOFString(DCM_PhotometricInterpretation, photometric)).good() && (photometric.length() > 0))
        {
            const char* c = photometric.c_str();  // guaranteed to be zero-terminated
            char cp[17];                          // legal CS cannot be larger than 16 characters plus 0 byte
            int i = 0;                            // current character
            while (*c && (i < 16))
            {
                if (isalpha(*c))
                    cp[i++] = toupper(*c);
                else if (isdigit(*c))
                    cp[i++] = *c;
                c++;
            }
            cp[i] = 0;         // write terminating zero
            photometric = cp;  // copy back into OFString

            // now browse PhotometricInterpretationNames
            i = 0;
            while (PhotometricInterpretationNames[i].Name)
            {
                if (photometric == PhotometricInterpretationNames[i].Name)
                    return PhotometricInterpretationNames[i].Type;
                i++;
            }
        }
    }
    return EPI_Unknown;
}

unsigned int DcmJp2kHelper::guessStreamBitness(const void* data, unsigned int len, int* width, int* height, int* num_components)
{
    if (!data || !len)
        return 0;
    return 0;  // syntax error, stop parsing
}
