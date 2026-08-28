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

#ifndef SOMI_DCMTK_DCMJP2K_DJ2KUTILS_H
#define SOMI_DCMTK_DCMJP2K_DJ2KUTILS_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofcond.h" /* for class OFCondition */
#include "dcmtk/oflog/oflog.h"
#include "dcmtk/dcmimgle/diutils.h" /* for EP_Interpretation */
#include "dcmtk/dcmjp2k/d2kdefine.h"

class DcmItem;

// global definitions for logging mechanism provided by the oflog module

OFLogger DCM_dcmjp2kGetLogger();

#define DCMJP2K_TRACE(msg) OFLOG_TRACE(DCM_dcmjp2kGetLogger(), msg)
#define DCMJP2K_DEBUG(msg) OFLOG_DEBUG(DCM_dcmjp2kGetLogger(), msg)
#define DCMJP2K_INFO(msg) OFLOG_INFO(DCM_dcmjp2kGetLogger(), msg)
#define DCMJP2K_WARN(msg) OFLOG_WARN(DCM_dcmjp2kGetLogger(), msg)
#define DCMJP2K_ERROR(msg) OFLOG_ERROR(DCM_dcmjp2kGetLogger(), msg)
#define DCMJP2K_FATAL(msg) OFLOG_FATAL(DCM_dcmjp2kGetLogger(), msg)

// JPEG-2000 library messaging initialization
void DCMJ2KInitLogMessaging();

/** describes the condition under which a compressed or decompressed image
 *  receives a new SOP instance UID.
 */
enum J2K_UIDCreation
{
    /** Upon compression, assign new SOP instance UID if compression is lossy.
     *  Upon decompression never assign new SOP instance UID.
     */
    EJ2KUC_default,

    /// always assign new SOP instance UID on compression and decompression
    EJ2KUC_always,

    /// never assign new SOP instance UID
    EJ2KUC_never
};

/** describes how the decoder should handle planar configuration of
 *  decompressed color images.
 */
enum J2K_PlanarConfiguration
{
    /// restore planar configuration as indicated in data set
    EJ2KPC_restore,

    /** automatically determine whether color-by-plane is required from
     *  the SOP Class UID and decompressed photometric interpretation
     */
    EJ2KPC_auto,

    /// always create color-by-pixel planar configuration
    EJ2KPC_colorByPixel,

    /// always create color-by-plane planar configuration
    EJ2KPC_colorByPlane
};

/** describes how the encoder handles the image bit depth
 *  upon lossy compression.
 */
enum J2K_CompressionBitDepth
{
    /// keep original bit depth
    EJ2KBD_original,

    /** limit bit depth to a certain value, i.e. scale down
     *  if the original image bit depth is larger
     */
    EJ2KBD_limit,

    /** force bit depth to a certain value, i.e. scale up
     *  or scale down the original image to match the given
     *  bit depth.
     */
    EJ2KBD_force
};

/** describes how the encoder build
 * progression order for layer, resolution, component and position
 */
enum J2K_Progression
{
    /// LRCP
    EJ2O_progression_lrcp,

    /// RLCP
    EJ2O_progression_rlcp,

    /// RPCL
    EJ2O_progression_rpcl,

    /// PCRL
    EJ2O_progression_pcrl,

    /// CPRL
    EJ2O_progression_cprl
};

/* describes format for encoder output data
 */
enum J2K_OutputFormat
{
    /// raw code-stream
    EJ2O_format_j2k,

    /// JP2
    EJ2O_format_jp2,

    /// HTJ2K
    EJ2O_format_htj2k
};

// CONDITION CONSTANTS

/// error condition constant: Too small buffer used for image data (internal error)
extern const OFCondition EC_J2KUncompressedBufferTooSmall;

/// error condition constant: Too small buffer used for compressed image data (internal error)
extern const OFCondition EC_J2KCompressedBufferTooSmall;

/// error condition constant: The image uses some features which the codec does not support
extern const OFCondition EC_J2KCodecUnsupportedImageType;

/// error condition constant: The codec was fed with invalid parameters (e.g. height = -1)
extern const OFCondition EC_J2KCodecInvalidParameters;

/// error condition constant: The codec was fed with unsupported parameters (e.g. 32 bit per sample)
extern const OFCondition EC_J2KCodecUnsupportedValue;

/// error condition constant: The compressed image is invalid
extern const OFCondition EC_J2KInvalidCompressedData;

/// error condition constant: The images' color transformation is not supported in this bit depth
extern const OFCondition EC_J2KUnsupportedBitDepthForTransform;

/// error condition constant: The images' color transformation is not supported
extern const OFCondition EC_J2KUnsupportedColorTransform;

/// error condition constant: Unsupported bit depth in JPEG-LS transfer syntax
extern const OFCondition EC_J2KUnsupportedBitDepth;

/// error condition constant: Cannot compute number of fragments for JPEG-LS frame
extern const OFCondition EC_J2KCannotComputeNumberOfFragments;

/// error condition constant: Image data mismatch between DICOM header and JPEG-LS bitstream
extern const OFCondition EC_J2KImageDataMismatch;

/// error condition constant: Unsupported photometric interpretation for near-lossless JPEG-LS compression
extern const OFCondition EC_J2KUnsupportedPhotometricInterpretation;

/// error condition constant: Unsupported pixel representation for near-lossless JPEG-LS compression
extern const OFCondition EC_J2KUnsupportedPixelRepresentation;

/// error condition constant: Unsupported type of image for JPEG-LS compression
extern const OFCondition EC_J2KUnsupportedImageType;

/// error condition constant: Trailing data after image
extern const OFCondition EC_J2KTooMuchCompressedData;

class DCMTK_DCMJP2K_EXPORT DcmJp2kHelper
{
public:
    /** helper function that locates the photometric interpretation attribute
     *  in a DICOM dataset and returns a parsed value.
     *  @param item the dataset in which the element is searched
     *  @return photometric interpretation enum, EPI_Unknown if unknown string or attribute missing
     */
    static EP_Interpretation getPhotometricInterpretation(DcmItem* item);

    /** helper function that validates input jpeg-2000 stream/jpx and is trying to detect stream bitness and
     *  optionally imae width/height and number of components
     *  @param data the pointer to memory containing jp2k stream data
     *  @param len is a number of bytes in jp2k stream
     *  @param width is a pointer to integer, receive image width if not NULL
     *  @param height is a pointer to integer, receive image height if not NULL
     *  @param num_components is a pointer to integer, receive image number of color components if not NULL
     *  @return depth of jpeg-2000 stream or 0 if it is not valid
     */
    static unsigned int guessStreamBitness(const void* data, unsigned int len, int* width, int* height, int* num_components);
};

#endif