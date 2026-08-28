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
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/ofstd/ofstd.h"

DJ2KCodecParameter::DJ2KCodecParameter(OFBool preferCookedEncoding,
    Uint32 fragmentSize,
    OFBool createOffsetTable,
    J2K_UIDCreation uidCreation,
    OFBool convertToSC,
    J2K_PlanarConfiguration planarConfiguration,
    OFBool ignoreOffsetTable,
    J2K_Progression progressionMode)
: DcmCodecParameter()
, fragmentSize_(fragmentSize)
, createOffsetTable_(createOffsetTable)
, preferCookedEncoding_(preferCookedEncoding)
, uidCreation_(uidCreation)
, convertToSC_(convertToSC)
, progressionMode_(progressionMode)
, planarConfiguration_(planarConfiguration)
, ignoreOffsetTable_(ignoreOffsetTable)
{
}


DJ2KCodecParameter::DJ2KCodecParameter(
    J2K_UIDCreation uidCreation, J2K_PlanarConfiguration planarConfiguration, OFBool ignoreOffsetTable)
: DcmCodecParameter()
, fragmentSize_(0)
, createOffsetTable_(OFTrue)
, preferCookedEncoding_(OFTrue)
, uidCreation_(uidCreation)
, convertToSC_(OFFalse)
, progressionMode_(EJ2O_progression_lrcp)
, planarConfiguration_(planarConfiguration)
, ignoreOffsetTable_(ignoreOffsetTable)
{
}

DJ2KCodecParameter::DJ2KCodecParameter(const DJ2KCodecParameter& arg)
: DcmCodecParameter(arg)

, fragmentSize_(arg.fragmentSize_)
, createOffsetTable_(arg.createOffsetTable_)
, preferCookedEncoding_(arg.preferCookedEncoding_)
, uidCreation_(arg.uidCreation_)
, convertToSC_(arg.convertToSC_)
, progressionMode_(arg.progressionMode_)
, planarConfiguration_(arg.planarConfiguration_)
, ignoreOffsetTable_(arg.ignoreOffsetTable_)
{
}

DJ2KCodecParameter::~DJ2KCodecParameter()
{
}

DcmCodecParameter* DJ2KCodecParameter::clone() const
{
    return new DJ2KCodecParameter(*this);
}

const char* DJ2KCodecParameter::className() const
{
    return "DJ2KCodecParameter";
}
