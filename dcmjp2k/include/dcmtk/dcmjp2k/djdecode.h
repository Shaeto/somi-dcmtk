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

#ifndef SOMI_DCMTK_DCMJP2K_DJDECODE_H
#define SOMI_DCMTK_DCMJP2K_DJDECODE_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oftypes.h"    /* for OFBool */
#include "dcmtk/dcmjp2k/dj2kutil.h" /* for enums */
#include "dcmtk/dcmjp2k/d2kdefine.h"

class DJ2KCodecParameter;
class DJ2KLosslessDecoder;
class DJ2KDecoder;
class DHTJ2KLosslessDecoder;
class DHTJ2KLosslessRPCLDecoder;
class DHTJ2KDecoder;

/** singleton class that registers decoders for all supported JPEG-2000 processes.
 */
class DCMTK_DCMJP2K_EXPORT DJ2KDecoderRegistration
{
public:
    /** registers decoder for all supported JPEG-2000 processes.
     *  If already registered, call is ignored unless cleanup() has
     *  been performed before.
     *  @param uidcreation flag indicating whether or not
     *    a new SOP Instance UID should be assigned upon decompression.
     *  @param planarconfig flag indicating how planar configuration
     *    of color images should be encoded upon decompression.
     *  @param ignoreOffsetTable flag indicating whether to ignore the offset table when decompressing multiframe images
     */
    static void registerCodecs(J2K_UIDCreation uidcreation = EJ2KUC_default,
        J2K_PlanarConfiguration planarconfig = EJ2KPC_restore,
        OFBool ignoreOffsetTable = OFFalse);

    /** deregisters decoders.
     *  Attention: Must not be called while other threads might still use
     *  the registered codecs, e.g. because they are currently decoding
     *  DICOM data sets through dcmdata.
     */
    static void cleanup();

  /** get version information of the JPEG-2000 library.
   *  @return name and version number of the JPEG-2000 library
   */
  static OFString getLibraryVersionString();

private:
    /// flag indicating whether the decoders are already registered.
    static OFBool registered_;

    /// pointer to codec parameter shared by all decoders
    static std::unique_ptr<DJ2KCodecParameter> cp_;

    /// pointer to lossless decoder
    static std::unique_ptr<DJ2KLosslessDecoder> losslessdecoder_;

    /// pointer to near-lossless decoder
    static std::unique_ptr<DJ2KDecoder> decoder_;

    static std::unique_ptr<DHTJ2KLosslessDecoder> htj2k_losslessdecoder_;

    static std::unique_ptr<DHTJ2KLosslessRPCLDecoder> htj2k_losslessrpcldecoder_;

    static std::unique_ptr<DHTJ2KDecoder> htj2k_decoder_;
};

#endif