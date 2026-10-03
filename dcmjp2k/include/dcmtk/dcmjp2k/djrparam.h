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

#ifndef SOMI_DCMTK_DCMJP2K_DJRPARAM_H
#define SOMI_DCMTK_DCMJP2K_DJRPARAM_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dcpixel.h" /* for class DcmRepresentationParameter */
#include "dcmtk/dcmjp2k/d2kdefine.h"
#include "dcmtk/dcmjp2k/dj2kutil.h" /* for enums */

/** representation parameter for JPEG-2000
 */
class DCMTK_DCMJP2K_EXPORT DJ2KRepresentationParameter : public DcmRepresentationParameter
{
public:
    /** constructor
     *  @param compressionRatio compression ratio (0.0 .. 1.0)
     *  @param losslessProcess true if lossless process is requested
     *  @param progressionMode defines progression order for layer, resolution, component and position
     *  @param outputFormat defines container type for output codestream
     */
    DJ2KRepresentationParameter(double compressionRatio = 1.0,
        OFBool losslessProcess = OFTrue,
        J2K_Progression progressionMode = EJ2O_progression_auto,
        J2K_OutputFormat outputFormat = EJ2O_format_j2k);

    /// copy constructor
    DJ2KRepresentationParameter(const DJ2KRepresentationParameter& arg);

    /// destructor
    virtual ~DJ2KRepresentationParameter();

    /** this methods creates a copy of type DcmRepresentationParameter *
     *  it must be overweritten in every subclass.
     *  @return copy of this object
     */
    virtual DcmRepresentationParameter* clone() const;

    /** returns the class name as string.
     *  can be used in operator== as poor man's RTTI replacement.
     */
    virtual const char* className() const override;

    /** compares an object to another DcmRepresentationParameter.
     *  Implementation must make sure that classes are comparable.
     *  @param arg representation parameter to compare with
     *  @return true if equal, false otherwise.
     */
    virtual OFBool operator==(const DcmRepresentationParameter& arg) const;

    /** returns the desired compression ratio parameter
     *  @return return desired compression ratio parameter
     */
    double getCompressionRatio() const
    {
        return compressionRatio_;
    }

    /** returns true if lossless compression is desired
     *  @return true if lossless compression is desired
     */
    OFBool useLosslessProcess() const
    {
        return losslessProcess_;
    }

    /** returns progression order for layer, resolution, component and position
     *  @return progression order
     */
    J2K_Progression getProgressionMode(E_TransferSyntax oxfer) const
    {
        if (progressionMode_ != EJ2O_progression_auto)
            return progressionMode_;

        return oxfer == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly ? EJ2O_progression_rpcl : EJ2O_progression_lrcp;
    }

    /** returns container type for output codestream
     *  @return container type
     */
    J2K_OutputFormat getOutputFormat() const
    {
        return outputFormat_;
    }

private:
    /** desired quality parameter
     *  Default is 1.0 (maximum quality).
     *  Ignored during lossless compression.
     */
    double compressionRatio_;

    /// true if lossless process should be used even in lossy transfer syntax
    OFBool losslessProcess_;

    /// defines progression order for layer, resolution, component and position
    J2K_Progression progressionMode_;

    /// defines container type for output codestream
    J2K_OutputFormat outputFormat_;
};

#endif