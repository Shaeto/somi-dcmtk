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
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/ofstd/ofstd.h"

DJ2KCodecParameter::DJ2KCodecParameter(Uint32 fragmentSize,
    OFBool createOffsetTable,
    J2K_UIDCreation uidCreation,
    OFBool convertToSC,
    J2K_PaletteColorTransform paletteColorTransform,
    J2K_PlanarConfiguration planarConfiguration,
    OFBool ignoreOffsetTable)
: DcmCodecParameter()
, fragmentSize_(fragmentSize)
, createOffsetTable_(createOffsetTable)
, uidCreation_(uidCreation)
, convertToSC_(convertToSC)
, paletteColorTransform_(paletteColorTransform)
, planarConfiguration_(planarConfiguration)
, ignoreOffsetTable_(ignoreOffsetTable)
{
}


DJ2KCodecParameter::DJ2KCodecParameter(
    J2K_UIDCreation uidCreation, J2K_PlanarConfiguration planarConfiguration, OFBool ignoreOffsetTable)
: DcmCodecParameter()
, fragmentSize_(0)
, createOffsetTable_(OFTrue)
, uidCreation_(uidCreation)
, convertToSC_(OFFalse)
, paletteColorTransform_(EJ2PC_auto)
, planarConfiguration_(planarConfiguration)
, ignoreOffsetTable_(ignoreOffsetTable)
{
}

DJ2KCodecParameter::DJ2KCodecParameter(const DJ2KCodecParameter& arg)
: DcmCodecParameter(arg)
, fragmentSize_(arg.fragmentSize_)
, createOffsetTable_(arg.createOffsetTable_)
, uidCreation_(arg.uidCreation_)
, convertToSC_(arg.convertToSC_)
, paletteColorTransform_(arg.paletteColorTransform_)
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
