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

#ifndef SOMI_DCMTK_DCMJP2K_DJCODECD_H
#define SOMI_DCMTK_DCMJP2K_DJCODECD_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dccodec.h" /* for class DcmCodec */
#include "dcmtk/ofstd/ofstring.h"

#include "dcmtk/dcmjp2k/djcparam.h"

/** abstract codec class for JPEG-2000 decoders.
 *  This abstract class contains most of the application logic
 *  needed for a dcmdata codec object that implements a JPEG-2000 decoder.
 *  This class only supports decompression, it neither implements
 *  encoding nor transcoding.
 */
class DJ2KDecoderBase : public DcmCodec
{
public:
    /// default constructor
    DJ2KDecoderBase();

    /// destructor
    virtual ~DJ2KDecoderBase();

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
     *  is able to Decode
     *  @return supported transfer syntax
     */
    virtual E_TransferSyntax supportedTransferSyntax() const = 0;

    // static private helper methods

    /** determines if a given image requires color-by-plane planar configuration
     *  depending on SOP Class UID (DICOM IOD) and photometric interpretation.
     *  All SOP classes defined in the 2003 edition of the DICOM standard or earlier
     *  are handled correctly.
     *  @param sopClassUID SOP Class UID
     *  @param photometricInterpretation decompressed photometric interpretation
     *  @return legal value for planar configuration
     */
    static Uint16 determinePlanarConfiguration(const OFString& sopClassUID, const OFString& photometricInterpretation);

    /** computes the number of fragments (pixel items) that comprise the current
     *  frame in the compressed pixel sequence. This method uses various approaches
     *  to compute the number of fragments for a frame, including a check of the
     *  offset table and checking the start of each fragment for JPEG SOI markers.
     *  @param numberOfFrames total number of frames of the DICOM object
     *  @param currentFrame index of current frame (0..numberOfFrames-1)
     *  @param startItem index of fragment (pixel item) the frame starts with
     *  @param ignoreOffsetTable flag instructing the method to ignore the offset table
     *    even if present and presumably useful
     *  @param pixSeq the compressed JPEG-2000 pixel sequence
     *  @return number of fragments for the current frame, zero upon error
     */
    static Uint32 computeNumberOfFragments(
        Sint32 numberOfFrames, Uint32 currentFrame, Uint32 startItem, OFBool ignoreOffsetTable, DcmPixelSequence* pixSeq);

    /** check whether the given buffer contains a JPEG-2000 start-of-image code
     *  @param fragmentData pointer to 4 or more bytes of JPEG-2000 data
     *  @returns true if the first four bytes of the code stream indicate that
     *     this fragment is the start of a new JPEG-2000 image, i.e. starts with
     *     an SOI marker followed by SOF, COM or APPn.
     */
    static OFBool isJPEGLSStartOfImage(Uint8* fragmentData);

    static Uint8 scanJpegDataForBitDepth(
        const Uint8* data, const Uint32 fragmentLength, int* width = NULL, int* height = NULL, int* num_components = NULL);
};

/** codec class for JPEG-2000 lossless only TS decoding
 */
class DJ2KLosslessDecoder : public DJ2KDecoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to Decode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for JPEG-2000 lossy and lossless TS decoding
 */
class DJ2KDecoder : public DJ2KDecoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};


/** codec class for HTJ2K Lossless Only Compression TS decoding
 */
class DHTJ2KLosslessDecoder : public DJ2KDecoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for HTJ2K Lossless Only Compression RPCL TS decoding
 */
class DHTJ2KLosslessRPCLDecoder : public DJ2KDecoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

/** codec class for HTJ2K lossy and lossless TS decoding
 */
class DHTJ2KDecoder : public DJ2KDecoderBase
{
    /** returns the transfer syntax that this particular codec
     *  is able to encode
     *  @return supported transfer syntax
     */
    E_TransferSyntax supportedTransferSyntax() const override;
};

#endif