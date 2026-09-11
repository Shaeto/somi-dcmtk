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
