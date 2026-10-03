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
class DJ2KEncoder;
class DHTJ2KLosslessEncoder;
class DHTJ2KLosslessRPCLEncoder;
class DHTJ2KEncoder;

/** singleton class that registers encoders for all supported JPEG-2000 processes.
 */
class DCMTK_DCMJP2K_EXPORT DJ2KEncoderRegistration
{
public:
    /** registers encoders for all supported JPEG-2000 processes.
     *  If already registered, call is ignored unless cleanup() has
     *  been performed before.
     *  @param fragmentSize              maximum fragment size (in kbytes) for compression, 0 for unlimited.
     *  @param createOffsetTable         create offset table during image compression
     *  @param uidCreation               mode for SOP Instance UID creation
     *  @param convertToSC               flag indicating whether image should be converted to Secondary Capture upon compression
     *  @param paletteColorTransform     mode for PALETTE COLOR pixels processing
     */
    static void registerCodecs(Uint32 fragmentSize = 0,
        OFBool createOffsetTable = OFTrue,
        J2K_UIDCreation uidCreation = EJ2KUC_default,
        OFBool convertToSC = OFFalse,
        J2K_PaletteColorTransform paletteColorTransform = EJ2PC_auto);

    /** deregisters encoders.
     *  Attention: Must not be called while other threads might still use
     *  the registered codecs, e.g. because they are currently encoding
     *  DICOM data sets through dcmdata.
     */
    static void cleanup();

  /** get version information of the JPEG-2000 library.
   *  @return name and version number of the JPEG-2000 library
   */
  static OFString getLibraryVersionString();

private:
    /// flag indicating whether the encoders are already registered.
    static OFBool registered_;

    /// pointer to codec parameter shared by all encoders
    static std::unique_ptr<DJ2KCodecParameter> cp_;

    /// pointer to encoder for lossless JPEG-2000
    static std::unique_ptr<DJ2KLosslessEncoder> jp2_losslessencoder_;

    /// pointer to encoder for lossless/lossy JPEG-2000
    static std::unique_ptr<DJ2KEncoder> jp2_encoder_;

    static std::unique_ptr<DHTJ2KLosslessEncoder> htj2k_losslessencoder_;

    static std::unique_ptr<DHTJ2KLosslessRPCLEncoder> htj2k_losslessrpclencoder_;

    static std::unique_ptr<DHTJ2KEncoder> htj2k_encoder_;
};

#endif