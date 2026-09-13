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

#ifndef SOMI_DCMTK_DCMJP2K_DJCODEC_H
#define SOMI_DCMTK_DCMJP2K_DJCODEC_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dccodec.h"  /* for class DcmCodec */
#include "dcmtk/dcmdata/dcofsetl.h" /* for struct DcmOffsetList */
#include "dcmtk/ofstd/ofstring.h"   /* for class OFString */

class DJ2KRepresentationParameter;
class DJ2KCodecParameter;
class DicomImage;

/** abstract codec class for JPEG-2000 encoders.
 *  This abstract class contains most of the application logic
 *  needed for a dcmdata codec object that implements a JPEG-2000 encoder
 *  This class only supports compression, it neither implements
 *  decoding nor transcoding.
 */
class DJ2KEncoderBase : public DcmCodec
{
public:
    /// default constructor
    DJ2KEncoderBase();

    /// destructor
    virtual ~DJ2KEncoderBase();

    /** decompresses the given pixel sequence and
     *  stores the result in the given uncompressedPixelData element.
     *  @param fromRepParam current representation parameter of compressed data, may be NULL
     *  @param pixSeq compressed pixel sequence
     *  @param uncompressedPixelData uncompressed pixel data stored in this element
     *  @param cp codec parameters for this codec
     *  @param objStack stack pointing to the location of the pixel data
     *    element in the current dataset.
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition decode(const DcmRepresentationParameter* fromRepParam,
        DcmPixelSequence* pixSeq,
        DcmPolymorphOBOW& uncompressedPixelData,
        const DcmCodecParameter* cp,
        const DcmStack& objStack,
        OFBool& removeOldRep) const override;

    /** decompresses a single frame from the given pixel sequence and
     *  stores the result in the given buffer.
     *  @param fromParam representation parameter of current compressed
     *    representation, may be NULL.
     *  @param fromPixSeq compressed pixel sequence
     *  @param cp codec parameters for this codec
     *  @param dataset pointer to dataset in which pixel data element is contained
     *  @param frameNo number of frame, starting with 0 for the first frame
     *  @param startFragment index of the compressed fragment that contains
     *    all or the first part of the compressed bitstream for the given frameNo.
     *    Upon successful return this parameter is updated to contain the index
     *    of the first compressed fragment of the next frame.
     *    When unknown, zero should be passed. In this case the decompression
     *    algorithm will try to determine the index by itself, which will always
     *    work if frames are decompressed in increasing order from first to last,
     *    but may fail if frames are decompressed in random order, multiple fragments
     *    per frame and multiple frames are present in the dataset, and the offset
     *    table is empty.
     *  @param buffer pointer to buffer where frame is to be stored
     *  @param bufSize size of buffer in bytes
     *  @param decompressedColorModel upon successful return, the color model
     *    of the decompressed image (which may be different from the one used
     *    in the compressed images) is returned in this parameter.
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition decodeFrame(const DcmRepresentationParameter* fromParam,
        DcmPixelSequence* fromPixSeq,
        const DcmCodecParameter* cp,
        DcmItem* dataset,
        Uint32 frameNo,
        Uint32& startFragment,
        void* buffer,
        Uint32 bufSize,
        OFString& decompressedColorModel) const override;

    /** compresses the given uncompressed DICOM image and stores
     *  the result in the given pixSeq element.
     *  @param pixelData pointer to the uncompressed image data in OW format
     *    and local byte order
     *  @param length of the pixel data field in bytes
     *  @param toRepParam representation parameter describing the desired
     *    compressed representation (e.g. JPEG quality)
     *  @param pixSeq compressed pixel sequence (pointer to new DcmPixelSequence object
     *    allocated on heap) returned in this parameter upon success.
     *  @param cp codec parameters for this codec
     *  @param objStack stack pointing to the location of the pixel data
     *    element in the current dataset.
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition encode(const Uint16* pixelData,
        const Uint32 length,
        const DcmRepresentationParameter* toRepParam,
        DcmPixelSequence*& pixSeq,
        const DcmCodecParameter* cp,
        DcmStack& objStack,
        OFBool& removeOldRep) const override;

    /** transcodes (re-compresses) the given compressed DICOM image and stores
     *  the result in the given toPixSeq element.
     *  @param fromRepType current transfer syntax of the compressed image
     *  @param fromRepParam current representation parameter of compressed data, may be NULL
     *  @param fromPixSeq compressed pixel sequence
     *  @param toRepParam representation parameter describing the desired
     *    new compressed representation (e.g. JPEG quality)
     *  @param toPixSeq compressed pixel sequence (pointer to new DcmPixelSequence object
     *    allocated on heap) returned in this parameter upon success.
     *  @param cp codec parameters for this codec
     *  @param objStack stack pointing to the location of the pixel data
     *    element in the current dataset.
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition encode(const E_TransferSyntax fromRepType,
        const DcmRepresentationParameter* fromRepParam,
        DcmPixelSequence* fromPixSeq,
        const DcmRepresentationParameter* toRepParam,
        DcmPixelSequence*& toPixSeq,
        const DcmCodecParameter* cp,
        DcmStack& objStack,
        OFBool& removeOldRep) const override;

    /** checks if this codec is able to convert from the
     *  given current transfer syntax to the given new
     *  transfer syntax
     *  @param oldRepType current transfer syntax
     *  @param newRepType desired new transfer syntax
     *  @return true if transformation is supported by this codec, false otherwise.
     */
    OFBool canChangeCoding(const E_TransferSyntax oldRepType, const E_TransferSyntax newRepType) const override;

    /** determines the effective value of BitsAllocated that a dataset will have
     *  after decompression of an image with the given values for bitsAllocated
     *  and bitsStored. This may differ from the bitsAllocated parameter for example
     *  if that value is not a multiple of 8. Returns zero if an image with the
     *  given parameters cannot be decoded with this codec.
     *  @param bitsAllocated current value of Bits Allocated
     *  @param bitsStored current value of Bits Stored
     *  @return value of BitsAllocated after decompression, 0 if no decompression possible
     */
    Uint16 decodedBitsAllocated(Uint16 bitsAllocated, Uint16 bitsStored) const override;

    /** determine color model of the decompressed image
     *  @param fromParam representation parameter of current compressed
     *    representation, may be NULL
     *  @param fromPixSeq compressed pixel sequence
     *  @param cp codec parameters for this codec
     *  @param dataset pointer to dataset in which pixel data element is contained
     *  @param dataset pointer to DICOM dataset in which this pixel data object
     *    is located. Used to access photometric interpretation.
     *  @param decompressedColorModel upon successful return, the color model
     *    of the decompressed image (which may be different from the one used
     *    in the compressed images) is returned in this parameter
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition determineDecompressedColorModel(const DcmRepresentationParameter* fromParam,
        DcmPixelSequence* fromPixSeq,
        const DcmCodecParameter* cp,
        DcmItem* dataset,
        OFString& decompressedColorModel) const override;

private:
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    virtual E_TransferSyntax supportedTransferSyntax() const = 0;

    /** JPEG-2000 encoder that moves Overlays to (60xx,3000) and only
     *  compresses the stored bits of the pixel cell.
     *  @param pixelData pointer to the uncompressed image data in OW format
     *    and local byte order
     *  @param length of the pixel data field in bytes
     *  @param dataset pointer to dataset containing image pixel module
     *  @param djrp representation parameter
     *  @param pixSeq pixel sequence to write to
     *  @param djcp codec parameter
     *  @param losslessProcess use reversible mathematical transformations (lossless)
     *  @param compressionRatio compression ratio returned upon success
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition jpeg2000Encode(const Uint16* pixelData,
        const Uint32 length,
        DcmItem* dataset,
        const DJ2KRepresentationParameter* djrp,
        DcmPixelSequence*& pixSeq,
        const DJ2KCodecParameter* djcp,
        OFBool losslessProcess,
        double& compressionRatio) const;

    /** for all overlay groups create (60xx,3000) Overlay Data.
     *  @param dataset dataset to be modified
     *  @param image DicomImage object for this dataset
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition adjustOverlays(DcmItem* dataset, DicomImage& image) const;

    /** create Lossy Image Compression and Lossy Image Compression Ratio.
     *  @param dataset dataset to be modified
     *  @param ratio image compression ratio > 1. This is the real effective ratio
     *    between compressed and uncompressed image,
     *    i. e. 30 means a 30:1 lossy compression.
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition updateLossyCompressionRatio(DcmItem* dataset, double ratio) const;

    /** create Derivation Description.
     *  @param dataset dataset to be modified
     *  @param djrp representation parameter passed to encode()
     *  @param ratio image compression ratio > 1. This is the real effective ratio
     *    between compressed and uncompressed image,
     *    i. e. 30 means a 30:1 lossy compression.
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition updateDerivationDescription(DcmItem* dataset, const DJ2KRepresentationParameter* djrp, double ratio) const;

    /** perform the JPEG-2000 compression of a single frame
     *  @param pixelSequence object in which the compressed frame is stored
     *  @param dimage DicomImage instance used to process frame
     *  @param photometricInterpretation photometric interpretation of the DICOM dataset
     *  @param offsetList list of frame offsets updated in this parameter
     *  @param compressedSize size of compressed frame returned in this parameter
     *  @param djcp parameters for the codec
     *  @param frame frame index
     *  @param losslessProcess use reversible mathematical transformations (lossless)
     *  @param compressionRatio compression ratio (0.0 .. 1.0) for lossy process
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition compressFrame(DcmPixelSequence* pixelSequence,
        DicomImage* dimage,
        DcmOffsetList& offsetList,
        unsigned long& compressedSize,
        const DJ2KCodecParameter* djcp,
        const DJ2KRepresentationParameter* djrp,
        Uint32 frame,
        OFBool losslessProcess,
        double compressionRatio) const;
};

/** codec class for JPEG-2000 lossless only TS encoding
 */
class DJ2KLosslessEncoder : public DJ2KEncoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for JPEG-2000 lossy and lossless TS encoding
 */
class DJ2KEncoder : public DJ2KEncoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/**
 * codec class for HTJ2K Lossless Only Compression TS encoding
 */
class DHTJ2KLosslessEncoder : public DJ2KEncoderBase
{
    /**
     * returns the transfer syntax that this particular codec
     * is able to encode
     * @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/**
 * codec class for HTJ2K Lossless Only Compression RPCL TS encoding
 */
class DHTJ2KLosslessRPCLEncoder : public DJ2KEncoderBase
{
    /**
     * returns the transfer syntax that this particular codec
     * is able to encode
     * @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/**
 * codec class for HTJ2K Lossless and Lossy Compression TS encoding
 */
class DHTJ2KEncoder : public DJ2KEncoderBase
{
    /**
     * returns the transfer syntax that this particular codec
     * is able to encode
     * @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

#endif