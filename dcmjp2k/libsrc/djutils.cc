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
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmdata/dcdeftag.h" /* for tag constants */
#include "dcmtk/dcmdata/dcitem.h"   /* for class DcmItem */
#include "dcmtk/dcmjp2k/dj2kutil.h"

#include "jp2kengine.h"

#include <istream>
#include <span>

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

EP_Interpretation DcmJp2kHelper::getPhotometricInterpretation(OFString photometric)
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
    return EPI_Unknown;
}

EP_Interpretation DcmJp2kHelper::getPhotometricInterpretation(DcmItem* item)
{
    if (item)
    {
        OFString photometric;
        if ((item->findAndGetOFString(DCM_PhotometricInterpretation, photometric)).good() && (photometric.length() > 0))
            return getPhotometricInterpretation(photometric);
    }
    return EPI_Unknown;
}

namespace
{
// обертка, которая превращает внешний буфер памяти в std::streambuf
// следует заменить на std::ispanstream в c++23
struct memory_buffer : std::streambuf
{
    memory_buffer(std::span<char> s)
    {
        setg(s.data(), s.data(), s.data() + s.size());
    }

protected:
    // Перемещение по относительному смещению (например, seekg(5, std::ios::cur))
    pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode which = std::ios_base::in) override
    {
        if (!(which & std::ios_base::in))
            return pos_type(off_type(-1));

        char* target = nullptr;
        if (dir == std::ios_base::beg)
        {
            target = eback() + off;  // От начала буфера
        }
        else if (dir == std::ios_base::cur)
        {
            target = gptr() + off;  // От текущей позиции
        }
        else if (dir == std::ios_base::end)
        {
            target = egptr() + off;  // От конца буфера
        }

        // Проверяем границы: нельзя выйти за пределы [eback, egptr]
        if (!target || target < eback() || target > egptr())
        {
            return pos_type(off_type(-1));
        }

        // Сдвигаем текущий указатель чтения (gptr) на новую позицию
        setg(eback(), target, egptr());
        return pos_type(target - eback());  // Возвращаем абсолютную позицию от начала
    }

    // Перемещение по абсолютной позиции (например, seekg(10))
    pos_type seekpos(pos_type pos, std::ios_base::openmode which = std::ios_base::in) override
    {
        return seekoff(off_type(pos), std::ios_base::beg, which);
    }
};

// Единый класс для удобства
struct memory_stream : private memory_buffer, public std::istream
{
    memory_stream(std::span<char> s) : memory_buffer(s), std::istream(static_cast<std::streambuf*>(this))
    {
    }
};
}

unsigned int DcmJp2kHelper::guessStreamBitness(
    const void* data, unsigned int len, unsigned int& width, unsigned int& height, unsigned int& num_components, bool& sgnd)
{
    if (!data || !len)
        return 0;

    memory_stream stream(std::span<char>{ reinterpret_cast<char*>(const_cast<void*>(data)), len });

    unsigned int prec;

    OFCondition cond = somi::jp2kHeaderInfo(stream, width, height, num_components, prec, sgnd);
    if (cond.bad())
        return 0;

    return prec;
}
