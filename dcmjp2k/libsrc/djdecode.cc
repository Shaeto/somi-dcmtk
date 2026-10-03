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
#include "dcmtk/dcmjp2k/djdecode.h"
#include "dcmtk/dcmdata/dccodec.h" /* for DcmCodecStruct */
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/dcmjp2k/djcodecd.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

#include "jp2kengine.h"

// initialization of static members
OFBool DJ2KDecoderRegistration::registered_ = OFFalse;
std::unique_ptr<DJ2KCodecParameter> DJ2KDecoderRegistration::cp_;
std::unique_ptr<DJ2KLosslessDecoder> DJ2KDecoderRegistration::losslessdecoder_;
std::unique_ptr<DJ2KDecoder> DJ2KDecoderRegistration::decoder_;
std::unique_ptr<DHTJ2KLosslessDecoder> DJ2KDecoderRegistration::htj2k_losslessdecoder_;
std::unique_ptr<DHTJ2KLosslessRPCLDecoder> DJ2KDecoderRegistration::htj2k_losslessrpcldecoder_;
std::unique_ptr<DHTJ2KDecoder> DJ2KDecoderRegistration::htj2k_decoder_;

void DJ2KDecoderRegistration::registerCodecs(
    J2K_UIDCreation uidcreation, J2K_PlanarConfiguration planarconfig, OFBool ignoreOffsetTable)
{
    DCMJ2KInitLogMessaging();

    if (!registered_)
    {
        try
        {
            somi::jp2kInitialize();

            cp_ = std::make_unique<DJ2KCodecParameter>(uidcreation, planarconfig, ignoreOffsetTable);

            losslessdecoder_ = std::make_unique<DJ2KLosslessDecoder>();
            DcmCodecList::registerCodec(losslessdecoder_.get(), NULL, cp_.get());

            decoder_ = std::make_unique<DJ2KDecoder>();
            DcmCodecList::registerCodec(decoder_.get(), NULL, cp_.get());

            htj2k_decoder_ = std::make_unique<DHTJ2KDecoder>();
            DcmCodecList::registerCodec(htj2k_decoder_.get(), NULL, cp_.get());

            htj2k_losslessdecoder_ = std::make_unique<DHTJ2KLosslessDecoder>();
            DcmCodecList::registerCodec(htj2k_losslessdecoder_.get(), NULL, cp_.get());

            htj2k_losslessrpcldecoder_ = std::make_unique<DHTJ2KLosslessRPCLDecoder>();
            DcmCodecList::registerCodec(htj2k_losslessrpcldecoder_.get(), NULL, cp_.get());

            registered_ = OFTrue;
        }
        catch (const std::exception&)
        {
        }
    }
}

void DJ2KDecoderRegistration::cleanup()
{
    if (registered_)
    {
        DcmCodecList::deregisterCodec(losslessdecoder_.get());
        DcmCodecList::deregisterCodec(decoder_.get());
        DcmCodecList::deregisterCodec(htj2k_decoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessdecoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessrpcldecoder_.get());

        losslessdecoder_.reset();
        decoder_.reset();
        htj2k_losslessdecoder_.reset();
        htj2k_losslessrpcldecoder_.reset();
        htj2k_decoder_.reset();
        cp_.reset();
        somi::jp2kDeInitialize();
        registered_ = OFFalse;
    }
}

OFString DJ2KDecoderRegistration::getLibraryVersionString()
{
    /* create version information */
    return somi::jp2kLibraryVersionString();
}
