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

#ifndef SOMI_DCMTK_DCMJP2K_DJCPARAM_H
#define SOMI_DCMTK_DCMJP2K_DJCPARAM_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dccodec.h"  /* for DcmCodecParameter */
#include "dcmtk/dcmjp2k/dj2kutil.h" /* for enums */

/** codec parameter for JPEG-2000 codecs
 */
class DJ2KCodecParameter : public DcmCodecParameter
{
public:
    /** constructor, for use with encoders.
     *  @param fragmentSize              maximum fragment size (in kbytes) for compression, 0 for unlimited.
     *  @param createOffsetTable         create offset table during image compression
     *  @param uidCreation               mode for SOP Instance UID creation
     *  @param convertToSC               flag indicating whether image should be converted to Secondary Capture upon compression
     *  @param paletteColorTransform     mode for PALETTE COLOR pixels processing
     *  @param planarConfiguration       flag describing how planar configuration of decompressed color images should be handled
     *  @param ignoreOffsetTable         flag indicating whether to ignore the offset table when decompressing multiframe images
     */
    DJ2KCodecParameter(Uint32 fragmentSize = 0,
        OFBool createOffsetTable = OFTrue,
        J2K_UIDCreation uidCreation = EJ2KUC_default,
        OFBool convertToSC = OFFalse,
        J2K_PaletteColorTransform paletteColorTransform = EJ2PC_auto,
        J2K_PlanarConfiguration planarConfiguration = EJ2KPC_restore,
        OFBool ignoreOffsetTable = OFFalse);

    /** constructor, for use with decoders. Initializes all encoder options to defaults.
     *  @param uidCreation               mode for SOP Instance UID creation (used both for encoding and decoding)
     *  @param planarConfiguration       flag describing how planar configuration of decompressed color images should be handled
     *  @param ignoreOffsetTable         flag indicating whether to ignore the offset table when decompressing multiframe images
     */
    DJ2KCodecParameter(J2K_UIDCreation uidCreation = EJ2KUC_default,
        J2K_PlanarConfiguration planarConfiguration = EJ2KPC_restore,
        OFBool ignoreOffsetTable = OFFalse);

    /// copy constructor
    DJ2KCodecParameter(const DJ2KCodecParameter& arg);

    /// destructor
    virtual ~DJ2KCodecParameter();

    /** this methods creates a copy of type DcmCodecParameter *
     *  it must be overweritten in every subclass.
     *  @return copy of this object
     */
    virtual DcmCodecParameter* clone() const;

    /** returns the class name as string.
     *  can be used as poor man's RTTI replacement.
     */
    virtual const char* className() const override;

    /** returns secondary capture conversion flag
     *  @return secondary capture conversion flag
     */
    OFBool getConvertToSC() const
    {
        return convertToSC_;
    }

    /** returns create offset table flag
     *  @return create offset table flag
     */
    OFBool getCreateOffsetTable() const
    {
        return createOffsetTable_;
    }

    /** returns mode for SOP Instance UID creation
     *  @return mode for SOP Instance UID creation
     */
    J2K_UIDCreation getUIDCreation() const
    {
        return uidCreation_;
    }

    /** returns PALETTE COLOR pixels processing mode
     *  @return PALETTE COLOR pixels processing mode
     */
    J2K_PaletteColorTransform getPaletteColorTransform() const
    {
        return paletteColorTransform_;
    }

    /** returns mode for handling planar configuration
     *  @return mode for handling planar configuration
     */
    J2K_PlanarConfiguration getPlanarConfiguration() const
    {
        return planarConfiguration_;
    }

    /** returns maximum fragment size (in kbytes) for compression, 0 for unlimited.
     *  @return maximum fragment size for compression
     */
    Uint32 getFragmentSize() const
    {
        return fragmentSize_;
    }

    /** returns true if the offset table should be ignored when decompressing multiframe images
     *  @return true if the offset table should be ignored when decompressing multiframe images
     */
    OFBool ignoreOffsetTable() const
    {
        return ignoreOffsetTable_;
    }

private:
    /// private undefined copy assignment operator
    DJ2KCodecParameter& operator=(const DJ2KCodecParameter&);

    // ****************************************************
    // **** Parameters describing the encoding process ****

    /// maximum fragment size (in kbytes) for compression, 0 for unlimited.
    Uint32 fragmentSize_;

    /// create offset table during image compression
    OFBool createOffsetTable_;

    /// mode for SOP Instance UID creation (used both for encoding and decoding)
    J2K_UIDCreation uidCreation_;

    /// flag indicating whether image should be converted to Secondary Capture upon compression
    OFBool convertToSC_;

    /// PALETTE COLOR pixels processing mode
    J2K_PaletteColorTransform paletteColorTransform_;

    // ****************************************************
    // **** Parameters describing the decoding process ****

    /// flag describing how planar configuration of decompressed color images should be handled
    J2K_PlanarConfiguration planarConfiguration_;

    /// flag indicating if temporary files should be kept, false if they should be deleted after use
    OFBool ignoreOffsetTable_;
};

#endif