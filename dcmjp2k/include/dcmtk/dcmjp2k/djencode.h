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

#ifndef SOMI_DCMTK_DCMJP2K_DJENCODE_H
#define SOMI_DCMTK_DCMJP2K_DJENCODE_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oftypes.h" /* for OFBool */
#include "dcmtk/dcmjp2k/dj2kutil.h"
#include "dcmtk/dcmdata/dctypes.h"  /* for Uint32 */
#include "dcmtk/dcmjp2k/djcparam.h" /* for class DJ2KCodecParameter */
#include "dcmtk/dcmjp2k/d2kdefine.h"

class DJ2KCodecParameter;
class DJ2KLosslessEncoder;
class DJ2KNearLosslessEncoder;
class DJPXLosslessEncoder;
class DJPXNearLosslessEncoder;
class DHTJ2KEncoder;
class DHTJ2KLosslessCompressionEncoder;
class DHTJ2KLosslessOnlyEncoder;

/** singleton class that registers encoders for all supported JPEG-LS processes.
 */
class DCMTK_DCMJP2K_EXPORT DJ2KEncoderRegistration
{
public:
    /** registers encoders for all supported JPEG-LS processes.
     *  If already registered, call is ignored unless cleanup() has
     *  been performed before.
     *  @param preferCookedEncoding      true if the "cooked" lossless encoder should be preferred over the "raw" one
     *  @param fragmentSize              maximum fragment size (in kbytes) for compression, 0 for unlimited.
     *  @param createOffsetTable         create offset table during image compression
     *  @param uidCreation               mode for SOP Instance UID creation
     *  @param convertToSC               flag indicating whether image should be converted to Secondary Capture upon compression
     *  @param jplsInterleaveMode        flag describing which interleave the JPEG-LS datastream should use
     */
    static void registerCodecs(OFBool preferCookedEncoding = OFTrue,
        Uint32 fragmentSize = 0,
        OFBool createOffsetTable = OFTrue,
        J2K_UIDCreation uidCreation = EJ2KUC_default,
        OFBool convertToSC = OFFalse,
        J2K_Progression progressionMode = EJ2O_progression_lrcp);

    /** deregisters encoders.
     *  Attention: Must not be called while other threads might still use
     *  the registered codecs, e.g. because they are currently encoding
     *  DICOM data sets through dcmdata.
     */
    static void cleanup();

private:
    /// flag indicating whether the encoders are already registered.
    static OFBool registered_;

    /// pointer to codec parameter shared by all encoders
    static std::unique_ptr<DJ2KCodecParameter> cp_;

    /// pointer to encoder for lossless JPEG-2000
    static std::unique_ptr<DJ2KLosslessEncoder> jp2_losslessencoder_;

    /// pointer to encoder for lossy JPEG-2000
    static std::unique_ptr<DJ2KNearLosslessEncoder> jp2_nearlosslessencoder_;

    /// pointer to encoder for lossless JPEG-2000 Multicomponent
    static std::unique_ptr<DJPXLosslessEncoder> jpx_losslessencoder_;

    /// pointer to encoder for lossy JPEG-2000 Multicomponent
    static std::unique_ptr<DJPXNearLosslessEncoder> jpx_nearlosslessencoder_;

    static std::unique_ptr<DHTJ2KEncoder> htj2k_encoder_;

    static std::unique_ptr<DHTJ2KLosslessOnlyEncoder> htj2k_losslessonlyencoder_;

    static std::unique_ptr<DHTJ2KLosslessCompressionEncoder> htj2k_nearlosslessencoder_;
};

#endif