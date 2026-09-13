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
#include "dcmtk/dcmjp2k/djrparam.h"
#include "dcmtk/ofstd/ofstd.h"

DJ2KRepresentationParameter::DJ2KRepresentationParameter(
    double compressRate, OFBool losslessProcess, J2K_Progression progressionMode, J2K_OutputFormat outputFormat)
: DcmRepresentationParameter()
, compressionRatio_(compressRate)
, losslessProcess_(losslessProcess)
, progressionMode_(progressionMode)
, outputFormat_(outputFormat)
{
}

DJ2KRepresentationParameter::DJ2KRepresentationParameter(const DJ2KRepresentationParameter& arg)
: DcmRepresentationParameter(arg)
, compressionRatio_(arg.compressionRatio_)
, losslessProcess_(arg.losslessProcess_)
, progressionMode_(arg.progressionMode_)
, outputFormat_(arg.outputFormat_)
{
}

DJ2KRepresentationParameter::~DJ2KRepresentationParameter()
{
}

DcmRepresentationParameter* DJ2KRepresentationParameter::clone() const
{
    return new DJ2KRepresentationParameter(*this);
}

const char* DJ2KRepresentationParameter::className() const
{
    return "DJ2KRepresentationParameter";
}

OFBool DJ2KRepresentationParameter::operator==(const DcmRepresentationParameter& arg) const
{
    const char* argname = arg.className();
    if (argname)
    {
        OFString argstring(argname);
        if (argstring == className())
        {
            const DJ2KRepresentationParameter& argll = OFreinterpret_cast(const DJ2KRepresentationParameter&, arg);
            if (losslessProcess_ && argll.losslessProcess_)
                return OFTrue;
            else if (losslessProcess_ != argll.losslessProcess_)
                return OFFalse;
            else if (compressionRatio_ != argll.compressionRatio_)
                return OFFalse;
            return OFTrue;
        }
    }
    return OFFalse;
}
