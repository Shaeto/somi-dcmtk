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

    /** lossless encoder that moves Overlays to (60xx,3000) and only
     *  compresses the stored bits of the pixel cell.
     *  @param pixelData pointer to the uncompressed image data in OW format
     *    and local byte order
     *  @param length of the pixel data field in bytes
     *  @param dataset pointer to dataset containing image pixel module
     *  @param djrp representation parameter
     *  @param pixSeq pixel sequence to write to
     *  @param djcp codec parameter
     *  @param compressionRatio compression ratio returned upon success
     *  @param nearLosslessDeviation maximum deviation for near-lossless encoding
     *  @return EC_Normal if successful, an error code otherwise.
     */
    OFCondition waveletEncode(const Uint16* pixelData,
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

    /** perform the lossless cooked compression of a single frame
     *  @param pixelSequence object in which the compressed frame is stored
     *  @param dimage DicomImage instance used to process frame
     *  @param photometricInterpretation photometric interpretation of the DICOM dataset
     *  @param offsetList list of frame offsets updated in this parameter
     *  @param compressedSize size of compressed frame returned in this parameter
     *  @param djcp parameters for the codec
     *  @param frame frame index
     *  @param nearLosslessDeviation maximum deviation for near-lossless encoding
     *  @return EC_Normal if successful, an error code otherwise
     */
    OFCondition compressFrame(DcmPixelSequence* pixelSequence,
        DicomImage* dimage,
        Uint16 imagePlanarConfiguration,
        DcmOffsetList& offsetList,
        unsigned long& compressedSize,
        const DJ2KCodecParameter* djcp,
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
class DJ2KNearLosslessEncoder : public DJ2KEncoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for JPEG-2000 Multicomponent lossy and lossless TS encoding
 */
class DJPXNearLosslessEncoder : public DJ2KEncoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for JPEG-2000 Multicomponent lossless only TS encoding
 */
class DJPXLosslessEncoder : public DJ2KEncoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/**
 * codec class for HTJ2K TS encoding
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

/**
 * codec class for HTJ2K Lossless Only TS encoding
 */
class DHTJ2KLosslessOnlyEncoder : public DJ2KEncoderBase
{
    /**
     * returns the transfer syntax that this particular codec
     * is able to encode
     * @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/**
 * codec class for HTJ2K Lossless Compression TS encoding
 */
class DHTJ2KLosslessCompressionEncoder : public DJ2KEncoderBase
{
    /**
     * returns the transfer syntax that this particular codec
     * is able to encode
     * @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

#endif