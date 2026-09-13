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

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofconsol.h"
#include "dcmtk/dcmdata/dctypes.h"
#include "dcmtk/dcmimgle/diimage.h"
#include "dcmtk/dcmimgle/dipixel.h"
#include "dcmtk/dcmjp2k/dipjp2.h"

#include "dcmtk/dcmjp2k/djcparam.h"
#include "jp2kengine.h"

#include <grok.h>

/*----------------*
 *  constructors  *
 *----------------*/

DiJPEG2000Plugin::DiJPEG2000Plugin() : DiPluginFormat()
{
    CodecType = EJ2CT_jpeg2000;
    Format = EJ2O_format_j2k;
    lossyMode = OFFalse;
    trueLosslessMode = OFFalse;
    force8BitMode = OFFalse;
    compressionRatio = 0.2;
    compressedSize = 0;
    tileSizeX = 0;
    tileSizeY = 0;
    numLevels = 6;
    progressionOrder = EJ2O_progression_auto;
}


DiJPEG2000Plugin::~DiJPEG2000Plugin()
{
}


/*------------------*
 *  implementation  *
 *------------------*/

void DiJPEG2000Plugin::setCodecType(J2K_CodecType codecType)
{
    CodecType = codecType;
}

void DiJPEG2000Plugin::setOutputFormat(J2K_OutputFormat format)
{
    Format = format;
}

void DiJPEG2000Plugin::setLossyMode(OFBool lossy_mode)
{
    lossyMode = lossy_mode;
}

void DiJPEG2000Plugin::setTrueLosslessMode(OFBool true_lossless_mode)
{
    trueLosslessMode = true_lossless_mode;
}

void DiJPEG2000Plugin::setForce8BitMode(OFBool force_8b_mode)
{
    force8BitMode = force_8b_mode;
}

void DiJPEG2000Plugin::setCompressionRatio(double ratio)
{
    if (ratio > 0.0 && ratio < 1.0)
        compressionRatio = ratio;
}

void DiJPEG2000Plugin::setCompressedSize(unsigned int size)
{
    compressedSize = size;
}

void DiJPEG2000Plugin::setTileSizeX(unsigned int size_x)
{
    tileSizeX = size_x;
}

void DiJPEG2000Plugin::setTileSizeY(unsigned int size_y)
{
    tileSizeY = size_y;
}

void DiJPEG2000Plugin::setLevels(unsigned int levels)
{
    numLevels = levels;
}

void DiJPEG2000Plugin::setProgressionOrder(J2K_Progression order)
{
    progressionOrder = order;
}

/* This function creates a JPEG-2000 file of the rendered DICOM pixel data,
 * with all grayscale transformations, rotation, scaling etc. applied.
 */

int DiJPEG2000Plugin::compressJPEG2000Rendered(DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const
{
    int result = 0;
    if (dimage == nullptr || stream.bad())
        return result;

    /* determine image parameters */
    int depth = dimage->getBits();
    if (force8BitMode)
        depth = 8;
    if ((depth < 1) || (depth > 16))
    {
        DCMJP2K_WARN("cannot compress image with " << depth << " bits/sample");
        return 0;
    }

    const DiPixel* dinter = dimage->getInterData();
    if (dinter == NULL)
        return 0;

    int samplesPerPixel = dinter->getPlanes();
    EP_Interpretation colorModel = dimage->getInternalColorModel();

    /* create bitmap with 8 or 16 bits per sample */
    size_t data_size = dimage->getOutputDataSize(depth);
    const void* data = dimage->getOutputData(frame, depth, 1 /*planar*/);
    if (data == NULL)
    {
        DCMJP2K_WARN("cannot access pixel data, JPEG-2000 export failed.");
        return 0;
    }
    if (data != nullptr)
    {
        uint8_t bytesPerSample;
        if (depth <= 8)
            bytesPerSample = 1;
        else if (depth <= 16)
            bytesPerSample = 2;
        else
            bytesPerSample = 4;

        // getOutputData всегд выдает беззнаковые числа
        bool sgnd = false;

        std::vector<std::span<const std::byte>> planes;
        uint64_t plane_size = data_size / samplesPerPixel;
        unsigned int planeShift = 1;
        for (auto p = 0; p < samplesPerPixel; ++p)
        {
            planes.emplace_back(reinterpret_cast<const std::byte*>(dimage->getOutputPlane(p)), plane_size);
        }

        if (somi::jp2kEncodeBuffer(dimage->getColumns(),
                dimage->getRows(),
                bytesPerSample * 8,
                depth,
                sgnd,
                colorModel,
                planes,
                planeShift,
                CodecType,
                progressionOrder,
                !lossyMode,
                compressionRatio,
                Format,
                stream)
                .good())
        {
            /* All done. */
            result = 1;
        }
    }
    /* delete pixel data */
    dimage->deleteOutputData();

    return result;
}

/* This function creates a JPEG-2000 file with the original DICOM pixel data,
 * without applying any grayscale transformation. This is the same algorithm
 * that is also applied by DCMTK's JPEG-2000 encoder.
 */
int DiJPEG2000Plugin::compressJPEG2000Lossless(DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const
{
    if (dimage == NULL)
        return 0;

    // access essential image parameters
    int width = dimage->getColumns();
    int height = dimage->getRows();
    int depth = dimage->getBits();
    if ((depth < 1) || (depth > 16))
    {
        DCMJP2K_WARN("cannot compress image with " << depth << " bits/sample");
        return 0;
    }

    const DiPixel* dinter = dimage->getInterData();
    if (dinter == nullptr)
        return 0;

    int samplesPerPixel = dinter->getPlanes();
    EP_Interpretation colorModel = dimage->getInternalColorModel();

    // get pointer to internal raw representation of image data
    const void* draw = dinter->getData();
    if (draw == nullptr)
        return 0;

    EP_Representation representation = dinter->getRepresentation();
    uint8_t bytesPerSample;
    bool sgnd;
    switch (representation)
    {
        case EPR_Sint8:
            bytesPerSample = 1;
            sgnd = true;
            break;
        case EPR_Sint16:
            bytesPerSample = 2;
            sgnd = true;
            break;
        case EPR_Uint8:
            bytesPerSample = 1;
            sgnd = false;
            break;
        case EPR_Uint16:
            bytesPerSample = 2;
            sgnd = false;
            break;
        case EPR_Sint32:
            bytesPerSample = 4;
            sgnd = true;
            break;
        case EPR_Uint32:
            bytesPerSample = 4;
            sgnd = false;
            break;
    }

    std::vector<std::span<const std::byte>> planes;
    uint64_t plane_size = width * height * bytesPerSample;
    unsigned int planeShift = 1;

    if (samplesPerPixel > 1)
    {
        // for multi-component images, dinter->getData() returns a pointer to an array
        // of pointers pointing to the real plane data
        const void* const* draw_array = OFstatic_cast(const void* const*, draw);

        for (auto p = 0; p < samplesPerPixel; ++p)
        {
            planes.emplace_back(reinterpret_cast<const std::byte*>(draw_array[p]) + frame * plane_size, plane_size);
        }
    }
    else
    {
        planes.emplace_back(reinterpret_cast<const std::byte*>(draw) + frame * plane_size, plane_size);
    }

    int result = 0;

    if (somi::jp2kEncodeBuffer(width,
            height,
            bytesPerSample * 8,
            depth,
            sgnd,
            colorModel,
            planes,
            planeShift,
            CodecType,
            progressionOrder,
            !lossyMode,
            compressionRatio,
            Format,
            stream)
            .good())
    {
        /* All done. */
        result = 1;
    }

    /* delete pixel data */
    dimage->deleteOutputData();

    return result;
}

int DiJPEG2000Plugin::write(DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const
{
    if (trueLosslessMode)
        return compressJPEG2000Lossless(dimage, stream, frame);
    else
        return compressJPEG2000Rendered(dimage, stream, frame);
}

OFString DiJPEG2000Plugin::getLibraryVersionString()
{
    /* create version information */
    return (OFString) "JPEG-2000 Grok version " + grk_version();
}
