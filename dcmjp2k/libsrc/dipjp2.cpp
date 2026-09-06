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
    Format = EJ2O_format_j2k;
    lossyMode = OFFalse;
    trueLosslessMode = OFFalse;
    force8BitMode = OFFalse;
    compressionRatio = 0.2;
    compressedSize = 0;
    tileSizeX = 0;
    tileSizeY = 0;
    numLevels = 6;
    progressionOrder = EJ2O_progression_def;
}


DiJPEG2000Plugin::~DiJPEG2000Plugin()
{
}


/*------------------*
 *  implementation  *
 *------------------*/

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

int DiJPEG2000Plugin::compressJPEG2000Rendered(DiImage* dimage,
    STD_NAMESPACE ostream& stream,
    const unsigned long frame) const
{
    int result = 0;
    if (dimage == nullptr || stream.bad())
        return result;

    /* determine image parameters */
    int depth = dimage->getBits();
    int out_depth = (depth > 8) ? 16 : 8;
    if (force8BitMode)
        out_depth = 8;
    EP_Interpretation colorModel = dimage->getInternalColorModel();
    int samplesPerPixel = 3;
    if ((colorModel == EPI_Monochrome1) || (colorModel == EPI_Monochrome2))
        samplesPerPixel = 1;

    /* create bitmap with 8 or 16 bits per sample */
    size_t data_size = dimage->getOutputDataSize(out_depth);
    const void* data = dimage->getOutputData(frame, out_depth, 1 /*planar*/);
    if (data == NULL)
    {
        DCMJP2K_WARN("cannot access pixel data, JPEG-2000 export failed.");
        return 0;
    }
    if (data != nullptr)
    {
        EP_Representation representation = dimage->getInterData()->getRepresentation();
        bool out_sgnd = representation == EPR_Sint8 || representation == EPR_Sint16 || representation == EPR_Sint32;

        std::vector<std::span<const std::byte>> planes;
        uint64_t plane_size = data_size / samplesPerPixel;
        for (auto p = 0; p < samplesPerPixel; ++p)
        {
            planes.emplace_back(reinterpret_cast<const std::byte*>(dimage->getOutputPlane(p)), plane_size);
        }

        somi::jp2kEncodeBufferFmt fmt = somi::jp2kEncodeBufferFmt::jp2;
        switch (Format)
        {
            case EJ2O_format_j2k:
                fmt = somi::jp2kEncodeBufferFmt::j2k;
                break;
            case EJ2O_format_jp2:
                fmt = somi::jp2kEncodeBufferFmt::jp2;
                break;
            case EJ2O_format_htj2k:
                fmt = somi::jp2kEncodeBufferFmt::htj2k;
                break;
        }

        if (somi::jp2kEncodeBuffer(dimage->getColumns(),
                dimage->getRows(),
                out_depth,
                out_sgnd,
                out_depth > 8 ? 2 : 1,
                colorModel,
                planes,
                fmt,
                progressionOrder,
                !lossyMode,
                compressionRatio,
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

int DiJPEG2000Plugin::compressJPEG2000Lossless(
    DiImage* dimage, STD_NAMESPACE ostream& stream, const unsigned long frame) const
{
    return 0;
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
