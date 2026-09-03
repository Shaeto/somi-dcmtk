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
#include "dcmtk/dcmjp2k/djcodecd.h"

#include "dcmtk/ofstd/ofstream.h"   /* for ofstream */
#include "dcmtk/ofstd/ofcast.h"     /* for casts */
#include "dcmtk/ofstd/offile.h"     /* for class OFFile */
#include "dcmtk/ofstd/ofstd.h"      /* for class OFStandard */
#include "dcmtk/dcmdata/dcdatset.h" /* for class DcmDataset */
#include "dcmtk/dcmdata/dcdeftag.h" /* for tag constants */
#include "dcmtk/dcmdata/dcpixseq.h" /* for class DcmPixelSequence */
#include "dcmtk/dcmdata/dcpxitem.h" /* for class DcmPixelItem */
#include "dcmtk/dcmdata/dcvrpobw.h" /* for class DcmPolymorphOBOW */
#include "dcmtk/dcmdata/dcswap.h"   /* for swapIfNecessary() */
#include "dcmtk/dcmdata/dcuid.h"    /* for dcmGenerateUniqueIdentifer()*/

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h" /* for class DicomImage */

#include "dcpixistream.h"
#include "jp2kengine.h"

E_TransferSyntax DJ2KLosslessDecoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000LosslessOnly;
}

E_TransferSyntax DJ2KNearLosslessDecoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000;
}

E_TransferSyntax DJPXLosslessDecoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000MulticomponentLosslessOnly;
}

E_TransferSyntax DJPXNearLosslessDecoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000Multicomponent;
}

E_TransferSyntax DHTJ2KDecoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000;
}

E_TransferSyntax DHTJ2KLosslessCompressionDecoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly;
}

E_TransferSyntax DHTJ2KLosslessOnlyDecoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000LosslessOnly;
}

// --------------------------------------------------------------------------

DJ2KDecoderBase::DJ2KDecoderBase() : DcmCodec()
{
}


DJ2KDecoderBase::~DJ2KDecoderBase()
{
}

OFBool DJ2KDecoderBase::canChangeCoding(const E_TransferSyntax oldRepType, const E_TransferSyntax newRepType) const
{
    // this codec only handles conversion from JPEG2000 or HTJ2K to uncompressed.

    DcmXfer newRep(newRepType);
    if (newRep.usesNativeFormat()
        && ((oldRepType == EXS_JPEG2000LosslessOnly) || (oldRepType == EXS_JPEG2000)
            || (oldRepType == EXS_JPEG2000MulticomponentLosslessOnly) || (oldRepType == EXS_JPEG2000Multicomponent)
            || (oldRepType == EXS_HighThroughputJPEG2000)
            || (oldRepType == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly)
            || (oldRepType == EXS_HighThroughputJPEG2000LosslessOnly)))
        return OFTrue;

    return OFFalse;
}

Uint16 DJ2KDecoderBase::decodedBitsAllocated(Uint16 /* bitsAllocated */, Uint16 bitsStored) const
{
    // this codec does not support images with less than 2 bits per sample
    if (bitsStored < 2)
        return 0;

    // for images with 2..8 bits per sample, BitsAllocated will be 8
    if (bitsStored <= 8)
        return 8;

    // for images with 9..16 bits per sample, BitsAllocated will be 16
    if (bitsStored <= 16)
        return 16;

    // this codec does not support images with more than 16 bits per sample
    return 0;
}

OFCondition DJ2KDecoderBase::determineDecompressedColorModel(const DcmRepresentationParameter* fromParam,
    DcmPixelSequence* fromPixSeq,
    const DcmCodecParameter* cp,
    DcmItem* dataset,
    OFString& decompressedColorModel) const
{
    if (dataset != NULL)
    {
        Uint16 imageSamplesPerPixel = 0;
        if (dataset->findAndGetUint16(DCM_SamplesPerPixel, imageSamplesPerPixel).bad())
            return EC_TagNotFound;

        EP_Interpretation colorModel = DcmJp2kHelper::getPhotometricInterpretation(dataset);

        switch (colorModel)
        {
            case EPI_Monochrome1:
            case EPI_Monochrome2:
                break;
            case EPI_PaletteColor:
                if (imageSamplesPerPixel == 1)
                {
                    colorModel = EPI_PaletteColor;
                }
                else if (imageSamplesPerPixel == 3)
                {
                    colorModel = EPI_RGB;  // или EPI_YBR_FULL
                }
                else
                    return EC_InvalidTag;
                break;
            case EPI_RGB:
                // проверять headerInfo.mct ?
                if (imageSamplesPerPixel != 3)
                    return EC_InvalidTag;
                colorModel = EPI_RGB;
                break;
            case EPI_ARGB:
                if (imageSamplesPerPixel != 4)
                    return EC_InvalidTag;
                colorModel = EPI_ARGB;
                break;
            case EPI_CMYK:
                if (imageSamplesPerPixel != 4)
                    return EC_InvalidTag;
                colorModel = EPI_CMYK;
                break;
            case EPI_YBR_Full:
            case EPI_YBR_RCT:
            case EPI_YBR_ICT:
            case EPI_YBR_Full_422:
            case EPI_YBR_Partial_422:
                if (imageSamplesPerPixel != 3)
                    return EC_InvalidTag;
                colorModel = EPI_RGB;  // EPI_YBR_FULL
                break;
            default:
                return EC_InvalidTag;
        }

        decompressedColorModel = DicomImage::getString(colorModel);
        return EC_Normal;
    }
    return EC_IllegalParameter;
}

OFCondition DJ2KDecoderBase::decode(const DcmRepresentationParameter* fromRepParam,
    DcmPixelSequence* pixSeq,
    DcmPolymorphOBOW& uncompressedPixelData,
    const DcmCodecParameter* cp,
    const DcmStack& objStack,
    OFBool& removeOldRep) const
{
    // this codec may modify the DICOM header such that the previous pixel
    // representation is not valid anymore. Indicate this to the caller
    // to trigger removal.
    removeOldRep = OFTrue;

    // retrieve pointer to dataset from parameter stack
    DcmStack localStack(objStack);
    (void) localStack.pop();                // pop pixel data element from stack
    DcmObject* dobject = localStack.pop();  // this is the item in which the pixel data is located
    if ((!dobject) || ((dobject->ident() != EVR_dataset) && (dobject->ident() != EVR_item)))
        return EC_InvalidTag;
    DcmItem* dataset = OFstatic_cast(DcmItem*, dobject);
    OFBool numberOfFramesPresent = OFFalse;

    // determine properties of uncompressed dataset
    Uint16 imageSamplesPerPixel = 0;
    if (dataset->findAndGetUint16(DCM_SamplesPerPixel, imageSamplesPerPixel).bad())
        return EC_TagNotFound;
    // we only handle one or three samples per pixel
    if ((imageSamplesPerPixel != 3) && (imageSamplesPerPixel != 1))
        return EC_InvalidTag;

    Uint16 imageRows = 0;
    if (dataset->findAndGetUint16(DCM_Rows, imageRows).bad())
        return EC_TagNotFound;
    if (imageRows < 1)
        return EC_InvalidTag;

    Uint16 imageColumns = 0;
    if (dataset->findAndGetUint16(DCM_Columns, imageColumns).bad())
        return EC_TagNotFound;
    if (imageColumns < 1)
        return EC_InvalidTag;

    // number of frames is an optional attribute - we don't mind if it isn't present.
    Sint32 imageFrames = 0;
    if (dataset->findAndGetSint32(DCM_NumberOfFrames, imageFrames).good())
        numberOfFramesPresent = OFTrue;

    if (imageFrames >= OFstatic_cast(Sint32, pixSeq->card()))
        imageFrames = pixSeq->card() - 1;  // limit number of frames to number of pixel items - 1
    if (imageFrames < 1)
        imageFrames = 1;  // default in case the number of frames attribute is absent or contains garbage

    Uint16 imageBitsStored = 0;
    if (dataset->findAndGetUint16(DCM_BitsStored, imageBitsStored).bad())
        return EC_TagNotFound;

    Uint16 imageBitsAllocated = 0;
    if (dataset->findAndGetUint16(DCM_BitsAllocated, imageBitsAllocated).bad())
        return EC_TagNotFound;

    Uint16 imageHighBit = 0;
    if (dataset->findAndGetUint16(DCM_HighBit, imageHighBit).bad())
        return EC_TagNotFound;

    // we only support up to 16 bits per sample
    if ((imageBitsStored < 1) || (imageBitsStored > 16))
        return EC_J2KUnsupportedBitDepth;

    Uint16 pixelRepresentation = 0;
    dataset->findAndGetUint16(DCM_PixelRepresentation, pixelRepresentation);

    // assume we can cast the codec parameter to what we need
    const DJ2KCodecParameter* djcp = OFreinterpret_cast(const DJ2KCodecParameter*, cp);

    OFBool ignoreOffsetTable = djcp->ignoreOffsetTable();

    // determine planar configuration for uncompressed data
    OFString imageSopClass;
    OFString imagePhotometricInterpretation;
    dataset->findAndGetOFString(DCM_SOPClassUID, imageSopClass);
    dataset->findAndGetOFString(DCM_PhotometricInterpretation, imagePhotometricInterpretation);

    Uint16 imagePlanarConfiguration = 0;  // 0 is color-by-pixel, 1 is color-by-plane
    if (imageSamplesPerPixel > 1)
    {
        switch (djcp->getPlanarConfiguration())
        {
            case EJ2KPC_restore:
                // get planar configuration from dataset
                imagePlanarConfiguration = 2;  // invalid value
                dataset->findAndGetUint16(DCM_PlanarConfiguration, imagePlanarConfiguration);
                // determine auto default if not found or invalid
                if (imagePlanarConfiguration > 1)
                    imagePlanarConfiguration = determinePlanarConfiguration(imageSopClass, imagePhotometricInterpretation);
                break;
            case EJ2KPC_auto:
                imagePlanarConfiguration = determinePlanarConfiguration(imageSopClass, imagePhotometricInterpretation);
                break;
            case EJ2KPC_colorByPixel:
                imagePlanarConfiguration = 0;
                break;
            case EJ2KPC_colorByPlane:
                imagePlanarConfiguration = 1;
                break;
        }
    }

    // заполняются после чтения данных потока
    Uint32 frameSize = 0, totalSize = 0;
    std::byte* pixeldata = nullptr;

    Sint32 currentFrame = 0;
    Uint32 currentItem = 1;  // item 0 contains the offset table
    OFBool done = OFFalse;
    Uint32 fragmentsForThisFrame = 0;

    Uint16 bytesPerSample = 1;

    // determine the number of bytes per sample (bits allocated) for the de-compressed object.
    if (imageBitsStored > 8)
        bytesPerSample = 2;
    else if (imageBitsAllocated > 8)
        bytesPerSample = 2;
    imageBitsAllocated = bytesPerSample * 8;

    OFCondition result = EC_Normal;
    while (!done)
    {
        DCMJP2K_INFO("Current Frame Number: " << currentFrame + 1);

        // compute the number of JPEG-2000 fragments we need in order to decode the next frame
        fragmentsForThisFrame = computeNumberOfFragments(imageFrames, currentFrame, currentItem, ignoreOffsetTable, pixSeq);
        if (fragmentsForThisFrame == 0)
            result = EC_J2KCannotComputeNumberOfFragments;

        DcmPixelItemStream code_stream(pixSeq, currentItem, currentItem + fragmentsForThisFrame);
        currentItem += fragmentsForThisFrame;

        result = somi::jp2kDecodeBuffer(code_stream,
            DcmJp2kHelper::getPhotometricInterpretation(imagePhotometricInterpretation),
            bytesPerSample,
            imagePlanarConfiguration == 0 ? somi::DataLayout::Interleaved : somi::DataLayout::Planar,
            [&](EP_Interpretation out_colorModel,
                unsigned int out_width,
                unsigned int out_height,
                unsigned int out_num_comps,
                unsigned int out_prec,
                bool out_sgnd,
                std::span<std::byte>& outBuffer) -> OFCondition
            {
                // Согласно требованиям стандарта DICOM (PS3.5, раздел 8.2),
                // метаданные в инкапсулированном (сжатом) файле обязаны быть строго
                // согласованы с характеристиками исходных несжатых данных,
                // из которых был получен сжатый поток.

                if (pixeldata != nullptr)
                {
                    // сравниваем данные из кодека с DICOM
                    if (out_num_comps != imageSamplesPerPixel)
                        return EC_J2KImageDataMismatch;
                    if (out_width != imageColumns)
                        return EC_J2KImageDataMismatch;
                    if (out_height != imageRows)
                        return EC_J2KImageDataMismatch;
                    if (out_prec != imageBitsStored)
                        return EC_J2KImageDataMismatch;
                    if (out_sgnd != (pixelRepresentation == 1))
                        return EC_J2KImageDataMismatch;
                    // заполняем данные о буфере назначения
                    outBuffer = std::span<std::byte>(pixeldata, frameSize);
                    return EC_Normal;
                }

                // время проверить заголовки и распределить данные
                if (out_width != imageColumns)
                    return EC_J2KImageDataMismatch;
                else if (out_height != imageRows)
                    return EC_J2KImageDataMismatch;

                // устанавливаем всё чему можно доверять
                // запоминаем выбранную цветовую модель
                imagePhotometricInterpretation = DicomImage::getString(out_colorModel);
                // количество компонент
                imageSamplesPerPixel = out_num_comps;
                // бит на компоненту
                imageBitsStored = out_prec;
                // номер старшего бита данных
                imageHighBit = imageBitsStored - 1;
                // знаковость данных
                pixelRepresentation = out_sgnd ? 1 : 0;

                // compute size of uncompressed frame, in bytes
                frameSize = bytesPerSample * imageRows * imageColumns * imageSamplesPerPixel;

                // check for overflow
                if (imageRows != 0
                    && frameSize / imageRows != (OFstatic_cast(Uint32, bytesPerSample) * imageColumns * imageSamplesPerPixel))
                {
                    DCMJP2K_WARN(
                        "cannot decompress image because uncompressed representation would exceed maximum possible size of PixelData attribute");
                    return EC_ElemLengthExceeds32BitField;
                }

                // compute size of pixel data attribute, in bytes
                totalSize = frameSize * imageFrames;

                // check for overflow
                if (totalSize == 0xFFFFFFFF || (frameSize != 0 && totalSize / frameSize != OFstatic_cast(Uint32, imageFrames)))
                {
                    DCMJP2K_WARN(
                        "cannot decompress image because uncompressed representation would exceed maximum possible size of PixelData attribute");
                    return EC_ElemLengthExceeds32BitField;
                }

                if (totalSize & 1)
                    totalSize++;  // align on 16-bit word boundary

                // allocate space for uncompressed pixel data element
                Uint16* pixeldata16 = nullptr;
                result = uncompressedPixelData.createUint16Array(totalSize / sizeof(Uint16), pixeldata16);
                if (result.bad())
                    return result;
                pixeldata = reinterpret_cast<std::byte*>(pixeldata16);

                outBuffer = std::span<std::byte>(pixeldata, frameSize);
                return EC_Normal;
            });

        if (result.bad())
        {
            // fix for stupid modalities with uncompressed icons in encoded dicoms
            if (result != EC_J2KInvalidCompressedData || code_stream.getTotalLength() != frameSize)
                return result;
            try
            {
                code_stream.seekg(0, std::ios::beg);
                code_stream.read(reinterpret_cast<char*>(pixeldata), frameSize);
                if (code_stream.gcount() != frameSize)
                    return EC_J2KImageDataMismatch;
            }
            catch (const std::exception&)
            {
                return EC_J2KImageDataMismatch;
            }
        }

        // decompression is complete, finally adjust byte order if necessary
        if (bytesPerSample == 2)  // we're writing bytes into words
        {
            result = swapIfNecessary(gLocalByteOrder, EBO_LittleEndian, pixeldata, totalSize, sizeof(Uint16));
            if (result.bad())
                return result;
        }

        // increment frame number, check if we're finished
        if (++currentFrame == imageFrames)
            done = OFTrue;
        pixeldata += frameSize;
    }

    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_SamplesPerPixel, imageSamplesPerPixel);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_PixelRepresentation, pixelRepresentation);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_BitsAllocated, imageBitsAllocated);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_BitsStored, imageBitsStored);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_HighBit, imageHighBit);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertOFStringArray(DCM_PhotometricInterpretation, imagePhotometricInterpretation);
    if (result.bad())
        return result;
    result = ((DcmItem*) dataset)->putAndInsertUint16(DCM_PlanarConfiguration, imagePlanarConfiguration);
    if (result.bad())
        return result;

    // Number of Frames might have changed in case the previous value was wrong
    if (numberOfFramesPresent || (imageFrames > 1))
    {
        char numBuf[20];
        sprintf(numBuf, "%ld", OFstatic_cast(long, imageFrames));
        result = ((DcmItem*) dataset)->putAndInsertString(DCM_NumberOfFrames, numBuf);
        if (result.bad())
            return result;
    }

    // the following operations do not affect the Image Pixel Module
    // but other modules such as SOP Common.  We only perform these
    // changes if we're on the main level of the dataset,
    // which should always identify itself as dataset, not as item.
    if ((dataset->ident() == EVR_dataset) && (djcp->getUIDCreation() == EJ2KUC_always))
    {
        // create new SOP instance UID
        result = DcmCodec::newInstance((DcmItem*) dataset, NULL, NULL, NULL);
        if (result.bad())
            return result;
    }

    return result;
}

OFCondition DJ2KDecoderBase::decodeFrame(const DcmRepresentationParameter* /* fromParam */,
    DcmPixelSequence* fromPixSeq,
    const DcmCodecParameter* cp,
    DcmItem* dataset,
    Uint32 frameNo,
    Uint32& currentItem,
    void* buffer,
    Uint32 bufSize,
    OFString& decompressedColorModel) const
{
    OFCondition result = EC_Normal;

    // assume we can cast the codec parameter to what we need
    const DJ2KCodecParameter* djcp = OFreinterpret_cast(const DJ2KCodecParameter*, cp);
    OFBool ignoreOffsetTable = djcp->ignoreOffsetTable();

    // determine properties of uncompressed dataset
    Uint16 imageSamplesPerPixel = 0;
    if (dataset->findAndGetUint16(DCM_SamplesPerPixel, imageSamplesPerPixel).bad())
        return EC_TagNotFound;
    // we only handle one or three samples per pixel
    if ((imageSamplesPerPixel != 3) && (imageSamplesPerPixel != 1))
        return EC_InvalidTag;

    Uint16 imageRows = 0;
    if (dataset->findAndGetUint16(DCM_Rows, imageRows).bad())
        return EC_TagNotFound;
    if (imageRows < 1)
        return EC_InvalidTag;

    Uint16 imageColumns = 0;
    if (dataset->findAndGetUint16(DCM_Columns, imageColumns).bad())
        return EC_TagNotFound;
    if (imageColumns < 1)
        return EC_InvalidTag;

    Uint16 imageBitsStored = 0;
    if (dataset->findAndGetUint16(DCM_BitsStored, imageBitsStored).bad())
        return EC_TagNotFound;

    Uint16 imageBitsAllocated = 0;
    if (dataset->findAndGetUint16(DCM_BitsAllocated, imageBitsAllocated).bad())
        return EC_TagNotFound;

    // we only support up to 16 bits per sample
    if ((imageBitsStored < 1) || (imageBitsStored > 16))
        return EC_J2KUnsupportedBitDepth;

    // determine the number of bytes per sample (bits allocated) for the de-compressed object.
    Uint16 bytesPerSample = 1;
    if (imageBitsStored > 8)
        bytesPerSample = 2;
    else if (imageBitsAllocated > 8)
        bytesPerSample = 2;

    Uint16 pixelRepresentation = 0;
    dataset->findAndGetUint16(DCM_PixelRepresentation, pixelRepresentation);

    // number of frames is an optional attribute - we don't mind if it isn't present.
    Sint32 imageFrames = 0;
    dataset->findAndGetSint32(DCM_NumberOfFrames, imageFrames).good();

    if (imageFrames >= OFstatic_cast(Sint32, fromPixSeq->card()))
        imageFrames = fromPixSeq->card() - 1;  // limit number of frames to number of pixel items - 1
    if (imageFrames < 1)
        imageFrames = 1;  // default in case the number of frames attribute is absent or contains garbage

    // determine planar configuration for uncompressed data
    OFString imageSopClass;
    OFString imagePhotometricInterpretation;
    dataset->findAndGetOFString(DCM_SOPClassUID, imageSopClass);
    dataset->findAndGetOFString(DCM_PhotometricInterpretation, imagePhotometricInterpretation);

    Uint16 imagePlanarConfiguration = 0;  // 0 is color-by-pixel, 1 is color-by-plane
    if (imageSamplesPerPixel > 1)
    {
        switch (djcp->getPlanarConfiguration())
        {
            case EJ2KPC_restore:
                // get planar configuration from dataset
                imagePlanarConfiguration = 2;  // invalid value
                dataset->findAndGetUint16(DCM_PlanarConfiguration, imagePlanarConfiguration);
                // determine auto default if not found or invalid
                if (imagePlanarConfiguration > 1)
                    imagePlanarConfiguration = determinePlanarConfiguration(imageSopClass, imagePhotometricInterpretation);
                break;
            case EJ2KPC_auto:
                imagePlanarConfiguration = determinePlanarConfiguration(imageSopClass, imagePhotometricInterpretation);
                break;
            case EJ2KPC_colorByPixel:
                imagePlanarConfiguration = 0;
                break;
            case EJ2KPC_colorByPlane:
                imagePlanarConfiguration = 1;
                break;
        }
    }

    // if the user has provided this information, we trust him.
    // If the user has passed a zero, try to find out ourselves.
    if (currentItem == 0)
    {
        result = determineStartFragment(frameNo, imageFrames, fromPixSeq, currentItem);
        if (result.bad())
            return result;
    }

    // We got all the data we need from the dataset, let's start decoding
    DCMJP2K_DEBUG("Starting to decode frame " << frameNo << " with fragment " << currentItem);

    Uint32 frameSize = 0;

    // compute size of uncompressed frame, in bytes
    frameSize = bytesPerSample * imageRows * imageColumns * imageSamplesPerPixel;

    // check for overflow
    if (imageRows != 0
        && frameSize / imageRows != (OFstatic_cast(Uint32, bytesPerSample) * imageColumns * imageSamplesPerPixel))
    {
        DCMJP2K_WARN(
            "cannot decompress image because uncompressed representation would exceed maximum possible size of PixelData attribute");
        return EC_ElemLengthExceeds32BitField;
    }

    if (frameSize > bufSize)
        return EC_IllegalParameter;

    // compute the number of JPEG-2000 fragments we need in order to decode the next frame
    Uint32 fragmentsForThisFrame = computeNumberOfFragments(imageFrames, frameNo, currentItem, ignoreOffsetTable, fromPixSeq);
    if (fragmentsForThisFrame == 0)
        result = EC_J2KCannotComputeNumberOfFragments;

    DcmPixelItemStream code_stream(fromPixSeq, currentItem, currentItem + fragmentsForThisFrame);
    currentItem += fragmentsForThisFrame;

    result = somi::jp2kDecodeBuffer(code_stream,
        DcmJp2kHelper::getPhotometricInterpretation(imagePhotometricInterpretation),
        bytesPerSample,
        imagePlanarConfiguration == 0 ? somi::DataLayout::Interleaved : somi::DataLayout::Planar,
        [&](EP_Interpretation out_colorModel,
            unsigned int out_width,
            unsigned int out_height,
            unsigned int out_num_comps,
            unsigned int out_prec,
            bool out_sgnd,
            std::span<std::byte>& outBuffer) -> OFCondition
        {
            // сверяем проверяем поля DICOM с данными из заголовка изображения
            if (out_width != imageColumns)
                return EC_J2KImageDataMismatch;
            if (out_height != imageRows)
                return EC_J2KImageDataMismatch;
            if (out_num_comps != imageSamplesPerPixel)
                return EC_J2KImageDataMismatch;
            if (out_prec != imageBitsStored)
                return EC_J2KImageDataMismatch;
            if (out_sgnd != (pixelRepresentation == 1))
                return EC_J2KImageDataMismatch;
            decompressedColorModel = DicomImage::getString(out_colorModel);
            outBuffer = std::span<std::byte>(static_cast<std::byte*>(buffer), bufSize);
            return EC_Normal;
        });

    if (result.bad())
    {
        // fix for stupid modalities with uncompressed icons in encoded dicoms
        if (result != EC_J2KInvalidCompressedData || code_stream.getTotalLength() != frameSize)
            return result;
        try
        {
            code_stream.seekg(0, std::ios::beg);
            code_stream.read(reinterpret_cast<char*>(buffer), frameSize);
            if (code_stream.gcount() != frameSize)
                return EC_J2KImageDataMismatch;
        }
        catch (const std::exception&)
        {
            return EC_J2KImageDataMismatch;
        }
    }

    // decompression is complete, finally adjust byte order if necessary
    if (bytesPerSample == 2)  // we're writing bytes into words
    {
        result = swapIfNecessary(gLocalByteOrder, EBO_LittleEndian, buffer, frameSize, sizeof(Uint16));
        if (result.bad())
            return result;
    }

    return result;
}

OFCondition DJ2KDecoderBase::encode(const Uint16* /* pixelData */,
    const Uint32 /* length */,
    const DcmRepresentationParameter* /* toRepParam */,
    DcmPixelSequence*& /* pixSeq */,
    const DcmCodecParameter* /* cp */,
    DcmStack& /* objStack */,
    OFBool& /* removeOldRep */) const
{
    // we are a decoder only
    return EC_IllegalCall;
}


OFCondition DJ2KDecoderBase::encode(const E_TransferSyntax /* fromRepType */,
    const DcmRepresentationParameter* /* fromRepParam */,
    DcmPixelSequence* /* fromPixSeq */,
    const DcmRepresentationParameter* /* toRepParam */,
    DcmPixelSequence*& /* toPixSeq */,
    const DcmCodecParameter* /* cp */,
    DcmStack& /* objStack */,
    OFBool& /* removeOldRep */) const
{
    // we don't support re-coding for now.
    return EC_IllegalCall;
}

Uint16 DJ2KDecoderBase::determinePlanarConfiguration(const OFString& sopClassUID, const OFString& photometricInterpretation)
{
    // Hardcopy Color Image always requires color-by-plane
    if (sopClassUID == UID_RETIRED_HardcopyColorImageStorage)
        return 1;

    // The 1996 Ultrasound Image IODs require color-by-plane if color model is YBR_FULL.
    if (photometricInterpretation == "YBR_FULL")
    {
        if ((sopClassUID == UID_UltrasoundMultiframeImageStorage) || (sopClassUID == UID_UltrasoundImageStorage))
            return 1;
    }

    // default for all other cases
    return 0;
}

Uint32 DJ2KDecoderBase::computeNumberOfFragments(
    Sint32 numberOfFrames, Uint32 currentFrame, Uint32 startItem, OFBool ignoreOffsetTable, DcmPixelSequence* pixSeq)
{
    unsigned long numItems = pixSeq->card();
    DcmPixelItem* pixItem = NULL;

    // We first check the simple cases, that is, a single-frame image,
    // the last frame of a multi-frame image and the standard case where we do have
    // a single fragment per frame.
    if ((numberOfFrames <= 1) || (currentFrame + 1 == OFstatic_cast(Uint32, numberOfFrames)))
    {
        // single-frame image or last frame. All remaining fragments belong to this frame
        return (numItems - startItem);
    }
    if (OFstatic_cast(Uint32, numberOfFrames + 1) == numItems)
    {
        // multi-frame image with one fragment per frame
        return 1;
    }

    OFCondition result = EC_Normal;
    if (!ignoreOffsetTable)
    {
        // We do have a multi-frame image with multiple fragments per frame, and we are
        // not working on the last frame. Let's check the offset table if present.
        result = pixSeq->getItem(pixItem, 0);
        if (result.good() && pixItem)
        {
            Uint32 offsetTableLength = pixItem->getLength();
            if (offsetTableLength == (OFstatic_cast(Uint32, numberOfFrames) * 4))
            {
                // offset table is non-empty and contains one entry per frame
                Uint8* offsetData = NULL;
                result = pixItem->getUint8Array(offsetData);
                if (result.good() && offsetData)
                {
                    // now we can access the offset table
                    Uint32* offsetData32 = OFreinterpret_cast(Uint32*, offsetData);

                    // extract the offset for the NEXT frame. This offset is guaranteed to exist
                    // because the "last frame/single frame" case is handled above.
                    Uint32 offset = offsetData32[currentFrame + 1];

                    // convert to local endian byte order (always little endian in file)
                    swapIfNecessary(gLocalByteOrder, EBO_LittleEndian, &offset, sizeof(Uint32), sizeof(Uint32));

                    // determine index of start fragment for next frame
                    Uint32 byteCount = 0;
                    Uint32 fragmentIndex = 1;
                    while ((byteCount < offset) && (fragmentIndex < numItems))
                    {
                        pixItem = NULL;
                        result = pixSeq->getItem(pixItem, fragmentIndex++);
                        if (result.good() && pixItem)
                        {
                            byteCount += pixItem->getLength() + 8;  // add 8 bytes for item tag and length
                            if ((byteCount == offset) && (fragmentIndex > startItem))
                            {
                                // bingo, we have found the offset for the next frame
                                return fragmentIndex - startItem;
                            }
                        }
                        else
                            break; /* something went wrong, break out of while loop */
                    } /* while */
                }
            }
        }
    }

    // So we have a multi-frame image with multiple fragments per frame and the
    // offset table is empty or wrong. Our last chance is to peek into the JPEG-2000
    // bistream and identify the start of the next frame.
    Uint32 nextItem = startItem;
    Uint8* fragmentData = NULL;
    while (++nextItem < numItems)
    {
        pixItem = NULL;
        result = pixSeq->getItem(pixItem, nextItem);
        if (result.good() && pixItem)
        {
            fragmentData = NULL;
            result = pixItem->getUint8Array(fragmentData);
            if (result.good() && fragmentData && (pixItem->getLength() > 3))
            {
                if (scanJpegDataForBitDepth(fragmentData, pixItem->getLength()))
                {
                    // found a JPEG-2000 SOI marker. Assume that this is the start of the next frame.
                    return (nextItem - startItem);
                }
            }
            else
                break; /* something went wrong, break out of while loop */
        }
        else
            break; /* something went wrong, break out of while loop */
    }

    // We're bust. No way to determine the number of fragments per frame.
    return 0;
}

OFBool DJ2KDecoderBase::isJPEGLSStartOfImage(Uint8* fragmentData)
{
    // A valid JPEG2000 bitstream will always start with an SOI marker FFD8, followed
    // by either an SOF55 (FFF7), COM (FFFE) or APPn (FFE0-FFEF) marker.
    if ((*fragmentData++) != 0xFF)
        return OFFalse;
    if ((*fragmentData++) != 0xD8)
        return OFFalse;
    if ((*fragmentData++) != 0xFF)
        return OFFalse;
    if ((*fragmentData == 0xF7) || (*fragmentData == 0xFE) || ((*fragmentData & 0xF0) == 0xE0))
    {
        return OFTrue;
    }
    return OFFalse;
}

static Uint16 readUint16(const Uint8* data)
{
    return (((Uint16) (*data) << 8) | ((Uint16) (*(data + 1))));
}

static Uint32 readUint32(const Uint8* data)
{
    return (
        ((Uint32) (*data) << 24) | ((Uint32) (*(data + 1)) << 16) | ((Uint32) (*(data + 2)) << 8) | ((Uint32) (*(data + 3))));
}

Uint8 DJ2KDecoderBase::scanJpegDataForBitDepth(
    const Uint8* data, const Uint32 fragmentLength, int* width, int* height, int* num_components)
{
    Uint32 offset = 0;
    while (offset + 4 < fragmentLength)
    {
        switch (readUint16(data + offset))
        {
            case 0xff4f:  // SOC
            case 0xff93:  // SOD
            case 0xffd9:  // EOC
            case 0xff92:  // EPH
                offset += 2;
                break;
            case 0xff51:  // SIZ!
                if (num_components)
                    *num_components = readUint16(data + offset + 38);
                if (width)
                    *width = readUint32(data + offset + 6);
                if (height)
                    *height = readUint32(data + offset + 10);
                return (data[offset + 40] & 0x7f) + 1;
            case 0xff52:  // COD
            case 0xff53:  // COC
            case 0xff55:  // TLM
            case 0xff57:  // PLM
            case 0xff58:  // PLT
            case 0xff5c:  // QCD
            case 0xff5d:  // QCC
            case 0xff5e:  // RGN
            case 0xff5f:  // POD
            case 0xff60:  // PPM
            case 0xff61:  // PPT
            case 0xff90:  // SOT
            case 0xff91:  // SOP
            case 0xff64:  // CME
                offset += readUint16(data + offset + 2) + 2;
                break;
            default:
                if ((data[offset] == 0xff) && (data[offset + 1] >= 0x30) && (data[offset + 1] <= 0x3f))  // RES reserved markers
                {
                    offset += 2;
                }
                else
                {
                    return 0;  // syntax error, stop parsing
                }
                break;
        }
    }  // while
    return 0;  // no SIZ marker found
}

OFCondition DJ2KDecoderBase::createPlanarConfiguration1Byte(Uint8* imageFrame, Uint16 columns, Uint16 rows)
{
    if (imageFrame == NULL)
        return EC_IllegalCall;

    unsigned long numPixels = columns * rows;
    if (numPixels == 0)
        return EC_IllegalCall;

    Uint8* buf = new Uint8[3 * numPixels + 3];
    if (buf)
    {
        memcpy(buf, imageFrame, (size_t) (3 * numPixels));
        Uint8* s = buf;                           // source
        Uint8* r = imageFrame;                    // red plane
        Uint8* g = imageFrame + numPixels;        // green plane
        Uint8* b = imageFrame + (2 * numPixels);  // blue plane
        for (unsigned long i = numPixels; i; i--)
        {
            *r++ = *s++;
            *g++ = *s++;
            *b++ = *s++;
        }
        delete[] buf;
    }
    else
        return EC_MemoryExhausted;
    return EC_Normal;
}


OFCondition DJ2KDecoderBase::createPlanarConfiguration1Word(Uint16* imageFrame, Uint16 columns, Uint16 rows)
{
    if (imageFrame == NULL)
        return EC_IllegalCall;

    unsigned long numPixels = columns * rows;
    if (numPixels == 0)
        return EC_IllegalCall;

    Uint16* buf = new Uint16[3 * numPixels + 3];
    if (buf)
    {
        memcpy(buf, imageFrame, (size_t) (3 * numPixels * sizeof(Uint16)));
        Uint16* s = buf;                           // source
        Uint16* r = imageFrame;                    // red plane
        Uint16* g = imageFrame + numPixels;        // green plane
        Uint16* b = imageFrame + (2 * numPixels);  // blue plane
        for (unsigned long i = numPixels; i; i--)
        {
            *r++ = *s++;
            *g++ = *s++;
            *b++ = *s++;
        }
        delete[] buf;
    }
    else
        return EC_MemoryExhausted;
    return EC_Normal;
}

OFCondition DJ2KDecoderBase::createPlanarConfiguration0Byte(Uint8* imageFrame, Uint16 columns, Uint16 rows)
{
    if (imageFrame == NULL)
        return EC_IllegalCall;

    unsigned long numPixels = columns * rows;
    if (numPixels == 0)
        return EC_IllegalCall;

    Uint8* buf = new Uint8[3 * numPixels + 3];
    if (buf)
    {
        memcpy(buf, imageFrame, (size_t) (3 * numPixels));
        Uint8* t = imageFrame;             // target
        Uint8* r = buf;                    // red plane
        Uint8* g = buf + numPixels;        // green plane
        Uint8* b = buf + (2 * numPixels);  // blue plane
        for (unsigned long i = numPixels; i; i--)
        {
            *t++ = *r++;
            *t++ = *g++;
            *t++ = *b++;
        }
        delete[] buf;
    }
    else
        return EC_MemoryExhausted;
    return EC_Normal;
}


OFCondition DJ2KDecoderBase::createPlanarConfiguration0Word(Uint16* imageFrame, Uint16 columns, Uint16 rows)
{
    if (imageFrame == NULL)
        return EC_IllegalCall;

    unsigned long numPixels = columns * rows;
    if (numPixels == 0)
        return EC_IllegalCall;

    Uint16* buf = new Uint16[3 * numPixels + 3];
    if (buf)
    {
        memcpy(buf, imageFrame, (size_t) (3 * numPixels * sizeof(Uint16)));
        Uint16* t = imageFrame;             // target
        Uint16* r = buf;                    // red plane
        Uint16* g = buf + numPixels;        // green plane
        Uint16* b = buf + (2 * numPixels);  // blue plane
        for (unsigned long i = numPixels; i; i--)
        {
            *t++ = *r++;
            *t++ = *g++;
            *t++ = *b++;
        }
        delete[] buf;
    }
    else
        return EC_MemoryExhausted;
    return EC_Normal;
}
