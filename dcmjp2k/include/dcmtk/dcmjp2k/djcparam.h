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

#ifndef SOMI_DCMTK_DCMJP2K_DJCPARAM_H
#define SOMI_DCMTK_DCMJP2K_DJCPARAM_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dccodec.h"  /* for DcmCodecParameter */
#include "dcmtk/dcmjp2k/dj2kutil.h" /* for enums */

/** codec parameter for JPEG-LS codecs
 */
class DJ2KCodecParameter : public DcmCodecParameter
{
public:
    /** constructor, for use with encoders.
     *  @param preferCookedEncoding      true if the "cooked" lossless encoder should be preferred over the "raw" one
     *  @param fragmentSize              maximum fragment size (in kbytes) for compression, 0 for unlimited.
     *  @param createOffsetTable         create offset table during image compression
     *  @param uidCreation               mode for SOP Instance UID creation
     *  @param convertToSC               flag indicating whether image should be converted to Secondary Capture upon compression
     *  @param planarConfiguration       flag describing how planar configuration of decompressed color images should be handled
     *  @param ignoreOffsetTable         flag indicating whether to ignore the offset table when decompressing multiframe images
     *  @param jplsInterleaveMode        flag describing which interleave the JPEG-LS datastream should use
     */
    DJ2KCodecParameter(OFBool preferCookedEncoding,
        Uint32 fragmentSize = 0,
        OFBool createOffsetTable = OFTrue,
        J2K_UIDCreation uidCreation = EJ2KUC_default,
        OFBool convertToSC = OFFalse,
        J2K_PlanarConfiguration planarConfiguration = EJ2KPC_restore,
        OFBool ignoreOffsetTable = OFFalse,
        J2K_Progression progressionMode = EJ2O_progression_lrcp);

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
    virtual const char* className() const;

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

    /** returns mode for handling planar configuration
     *  @return mode for handling planar configuration
     */
    J2K_PlanarConfiguration getPlanarConfiguration() const
    {
        return planarConfiguration_;
    }

    /** returns flag indicating whether or not the "cooked" lossless encoder
     *  should be preferred over the "raw" one
     *  @return raw/cooked lossless encoding flag
     */
    OFBool cookedEncodingPreferred() const
    {
        return preferCookedEncoding_;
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

    /** returns the progression mode which the encoder should use
     *  @return the progression mode which the encoder should use
     */
    J2K_Progression getProgressionMode() const
    {
        return progressionMode_;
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

    /// Flag indicating if the "cooked" lossless encoder should be preferred over the "raw" one
    OFBool preferCookedEncoding_;

    /// mode for SOP Instance UID creation (used both for encoding and decoding)
    J2K_UIDCreation uidCreation_;

    /// flag indicating whether image should be converted to Secondary Capture upon compression
    OFBool convertToSC_;

    /// Flag describing the interleave mode which the encoder will use
    J2K_Progression progressionMode_;

    // ****************************************************
    // **** Parameters describing the decoding process ****

    /// flag describing how planar configuration of decompressed color images should be handled
    J2K_PlanarConfiguration planarConfiguration_;

    /// flag indicating if temporary files should be kept, false if they should be deleted after use
    OFBool ignoreOffsetTable_;
};

#endif