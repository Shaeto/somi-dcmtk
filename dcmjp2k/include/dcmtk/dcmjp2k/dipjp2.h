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

#ifndef SOMI_DCMTK_DIPJP2_H
#define SOMI_DCMTK_DIPJP2_H

#include "dcmtk/config/osconfig.h"

#include "dcmtk/dcmimgle/diplugin.h"
#include "dcmtk/dcmjpeg/djutils.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"
#include "dcmtk/dcmjp2k/d2kdefine.h"

/*------------------------*
 *  forward declarations  *
 *------------------------*/

class DiImage;


/*---------------------*
 *  class declaration  *
 *---------------------*/

/** Implementation of a JPEG-2000 plugin for the dcmimgle/dcmimage library
 */
class DCMTK_DCMJP2K_EXPORT DiJPEG2000Plugin : public DiPluginFormat
{
public:
    /** constructor
     */
    DiJPEG2000Plugin();

    /** destructor
     */
    virtual ~DiJPEG2000Plugin();

    /** write given image to a file stream (JPEG-2000 format)
     *  @param image pointer to DICOM image object to be written
     *  @param stream stream to which the image is written (open in binary mode!)
     *  @param frame index of frame used for output (default: first frame = 0)
     *  @return true if successful, false otherwise
     */
    virtual int write(DiImage* image, STD_NAMESPACE ostream& stream, const unsigned long frame = 0) const;

    /** callback function used to report IJG warning messages and the like.
     *  Should not be called by user code directly.
     *  @param arg opaque pointer to JPEG compress structure
     */
    void outputMessage(void* arg) const;

    /** get version information of the JP2000 library.
     *  Typical output format: "JPEG-2000"
     *  @return name and version number of the JP2000 library
     */
    static OFString getLibraryVersionString();

    /**
     * Define codec
     */
    void setCodecType(J2K_CodecType codecType);

    /**
     * Define output data format
     */
    void setOutputFormat(J2K_OutputFormat format);

    /**
     * This options selects the JPEG 2000 (lossy and lossless) transfer syntax
     * and performs a lossy compression
     */
    void setLossyMode(OFBool lossy_mode);

    /**
     * OFTrue  - This options selects the JPEG 2000 lossless only transfer syntax
     *           and performs a lossless compression
     * OFFalse - This options selects the JPEG 2000 (lossy and lossless) transfer syntax
     *           and performs a lossless compression
     */
    void setTrueLosslessMode(OFBool true_lossless_mode);

    /**
     * force image bit depth to b bits/sample
     */
    void setForce8BitMode(OFBool force_8b_mode);

    /**
     * This option specifies the compression ratio for lossy compression.
     * The default ratio of 0.2 means that the image will be compressed
     * to 20% of the original size. The original size is caculated based
     * on Bits Stored, not Bits Allocated (i.e. may be smaller than the
     * size of the raw Pixel Data element)
     */
    void setCompressionRatio(double ratio);

    /**
     * This option requests the codec to compress each frame of the DICOM
     * image to a approximate absolute size, which must be specified in
     * bytes.
     */
    void setCompressedSize(unsigned int size);

    /**
     * nominal tile width (default: image width)
     */
    void setTileSizeX(unsigned int size_x);

    /**
     * nominal tile height (default: image height)
     */
    void setTileSizeY(unsigned int size_y);

    /**
     * number of wavelet resolution levels (default: 6)
     */
    void setLevels(unsigned int levels);

    /**
     * progression order for layer, resolution, component and position
     * (default: LRCP)
     */
    void setProgressionOrder(J2K_Progression order);

private:
    /// JPEG-2000 codec type (default: EJ2CT_jpeg2000)
    J2K_CodecType CodecType;

    /// JPEG-2000 encoder output data format (default: EJ2O_format_j2c)
    J2K_OutputFormat Format;

    /// lossy mode (default: false)
    OFBool lossyMode;

    /// true lossless mode (default: false)
    OFBool trueLosslessMode;

    /// force 8-bit mode (default: false)
    OFBool force8BitMode;

    /// compression ratio, 0 < r < 1.0 (default: 0.2)
    double compressionRatio;

    /// compress each frame to approx. s bytes (default: 0)
    unsigned int compressedSize;

    /// nominal tile width (default: image width)
    unsigned int tileSizeX;

    /// nominal tile height (default: image height)
    unsigned int tileSizeY;

    /// number of wavelet resolution levels
    unsigned int numLevels;

    /// progression order for layer, resolution, component and position
    J2K_Progression progressionOrder;

    int compressJPEG2000Rendered(DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const;

    int compressJPEG2000Lossless(DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const;
};

#endif