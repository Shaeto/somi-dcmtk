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
#include "dcmtk/dcmjp2k/djencode.h"
#include "dcmtk/dcmdata/dccodec.h" /* for DcmCodecStruct */
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/dcmjp2k/djcodece.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

#include "jp2kengine.h"

// initialization of static members
OFBool DJ2KEncoderRegistration::registered_ = OFFalse;
std::unique_ptr<DJ2KCodecParameter> DJ2KEncoderRegistration::cp_;
std::unique_ptr<DJ2KLosslessEncoder> DJ2KEncoderRegistration::jp2_losslessencoder_;
std::unique_ptr<DJ2KEncoder> DJ2KEncoderRegistration::jp2_encoder_;
std::unique_ptr<DHTJ2KLosslessEncoder> DJ2KEncoderRegistration::htj2k_losslessencoder_;
std::unique_ptr<DHTJ2KLosslessRPCLEncoder> DJ2KEncoderRegistration::htj2k_losslessrpclencoder_;
std::unique_ptr<DHTJ2KEncoder> DJ2KEncoderRegistration::htj2k_encoder_;

void DJ2KEncoderRegistration::registerCodecs(Uint32 fragmentSize,
    OFBool createOffsetTable,
    J2K_UIDCreation uidCreation,
    OFBool convertToSC,
    J2K_PaletteColorTransform paletteColorTransform)
{
    DCMJ2KInitLogMessaging();

    if (!registered_)
    {
        try
        {
            somi::jp2kInitialize();

            cp_ = std::make_unique<DJ2KCodecParameter>(
                fragmentSize, createOffsetTable, uidCreation, convertToSC, paletteColorTransform, EJ2KPC_restore, OFFalse);

            jp2_losslessencoder_ = std::make_unique<DJ2KLosslessEncoder>();
            DcmCodecList::registerCodec(jp2_losslessencoder_.get(), NULL, cp_.get());

            jp2_encoder_ = std::make_unique<DJ2KEncoder>();
            DcmCodecList::registerCodec(jp2_encoder_.get(), NULL, cp_.get());

            htj2k_losslessencoder_ = std::make_unique<DHTJ2KLosslessEncoder>();
            DcmCodecList::registerCodec(htj2k_losslessencoder_.get(), NULL, cp_.get());

            htj2k_losslessrpclencoder_ = std::make_unique<DHTJ2KLosslessRPCLEncoder>();
            DcmCodecList::registerCodec(htj2k_losslessrpclencoder_.get(), NULL, cp_.get());

            htj2k_encoder_ = std::make_unique<DHTJ2KEncoder>();
            DcmCodecList::registerCodec(htj2k_encoder_.get(), NULL, cp_.get());

            registered_ = OFTrue;
        }
        catch (const std::exception&)
        {
        }
    }
}

void DJ2KEncoderRegistration::cleanup()
{
    if (registered_)
    {
        DcmCodecList::deregisterCodec(jp2_losslessencoder_.get());
        DcmCodecList::deregisterCodec(jp2_encoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessencoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessrpclencoder_.get());
        DcmCodecList::deregisterCodec(htj2k_encoder_.get());

        jp2_losslessencoder_.reset();
        jp2_encoder_.reset();
        htj2k_losslessencoder_.reset();
        htj2k_losslessrpclencoder_.reset();
        htj2k_encoder_.reset();
        cp_.reset();
        somi::jp2kDeInitialize();
        registered_ = OFFalse;
    }
}

OFString DJ2KEncoderRegistration::getLibraryVersionString()
{
    /* create version information */
    return somi::jp2kLibraryVersionString();
}
