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
std::unique_ptr<DJ2KNearLosslessDecoder> DJ2KDecoderRegistration::nearlosslessdecoder_;
std::unique_ptr<DJPXLosslessDecoder> DJ2KDecoderRegistration::jpx_losslessdecoder_;
std::unique_ptr<DJPXNearLosslessDecoder> DJ2KDecoderRegistration::jpx_nearlosslessdecoder_;
std::unique_ptr<DHTJ2KDecoder> DJ2KDecoderRegistration::htj2k_decoder_;
std::unique_ptr<DHTJ2KLosslessCompressionDecoder> DJ2KDecoderRegistration::htj2k_losslessdecoder_;
std::unique_ptr<DHTJ2KLosslessOnlyDecoder> DJ2KDecoderRegistration::htj2k_losslessonlydecoder_;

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

            nearlosslessdecoder_ = std::make_unique<DJ2KNearLosslessDecoder>();
            DcmCodecList::registerCodec(nearlosslessdecoder_.get(), NULL, cp_.get());

            jpx_losslessdecoder_ = std::make_unique<DJPXLosslessDecoder>();
            DcmCodecList::registerCodec(jpx_losslessdecoder_.get(), NULL, cp_.get());

            jpx_nearlosslessdecoder_ = std::make_unique<DJPXNearLosslessDecoder>();
            DcmCodecList::registerCodec(jpx_nearlosslessdecoder_.get(), NULL, cp_.get());

            htj2k_decoder_ = std::make_unique<DHTJ2KDecoder>();
            DcmCodecList::registerCodec(htj2k_decoder_.get(), NULL, cp_.get());

            htj2k_losslessdecoder_ = std::make_unique<DHTJ2KLosslessCompressionDecoder>();
            DcmCodecList::registerCodec(htj2k_losslessdecoder_.get(), NULL, cp_.get());

            htj2k_losslessonlydecoder_ = std::make_unique<DHTJ2KLosslessOnlyDecoder>();
            DcmCodecList::registerCodec(htj2k_losslessonlydecoder_.get(), NULL, cp_.get());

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
        DcmCodecList::deregisterCodec(nearlosslessdecoder_.get());
        DcmCodecList::deregisterCodec(jpx_losslessdecoder_.get());
        DcmCodecList::deregisterCodec(jpx_nearlosslessdecoder_.get());
        DcmCodecList::deregisterCodec(htj2k_decoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessdecoder_.get());
        DcmCodecList::deregisterCodec(htj2k_losslessonlydecoder_.get());

        losslessdecoder_.reset();
        nearlosslessdecoder_.reset();
        jpx_losslessdecoder_.reset();
        jpx_nearlosslessdecoder_.reset();
        htj2k_decoder_.reset();
        htj2k_losslessdecoder_.reset();
        htj2k_losslessonlydecoder_.reset();
        cp_.reset();
        somi::jp2kDeInitialize();
        registered_ = OFFalse;
    }
}
