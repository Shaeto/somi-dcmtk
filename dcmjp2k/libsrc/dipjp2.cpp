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
    progressionOrder = EJ2O_progression_lrcp;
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

int DiJPEG2000Plugin::write(DiImage* image, STD_NAMESPACE ostream& stream, const unsigned long frame) const
{
    int result = 0;
    if (image == nullptr || stream.bad())
        return result;

    const void* data = image->getOutputData(frame, 8 /*bits*/, 1 /*planar*/);
    if (data != NULL)
    {
        EP_Interpretation colorModel = image->getInternalColorModel();
        const OFBool isMono = (colorModel == EPI_Monochrome1) || (colorModel == EPI_Monochrome2);

        /* taking the address of the variable prevents register allocation
         * which is needed here because otherwise longjmp might clobber
         * the content of the variable
         */
        if (isMono)
        {
            /* nothing */
        };

        std::vector<std::span<const std::byte>> planes;
        int num_planes = image->getInterData()->getPlanes();
        uint64_t plane_size = image->getColumns() * image->getRows();
        for (auto p = 0; p < num_planes; ++p)
        {
            planes.emplace_back(reinterpret_cast<const std::byte*>(image->getOutputPlane(p)), plane_size);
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

        if (somi::jp2kEncodeBuffer(image->getColumns(),
                image->getRows(),
                8,
                false,
                1,
                colorModel,
                somi::DataLayout::Interleaved,
                planes,
                fmt,
                (trueLosslessMode || !lossyMode),
                compressionRatio,
                stream)
                .good())
        {
            /* All done. */
            result = 1;
        }
    }
    /* delete pixel data */
    image->deleteOutputData();

    return result;
}

OFString DiJPEG2000Plugin::getLibraryVersionString()
{
    /* create version information */
    return (OFString) "JPEG-2000 Grok version " + grk_version();
}
