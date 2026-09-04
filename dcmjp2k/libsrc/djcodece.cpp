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
#include "dcmtk/dcmjp2k/djcodece.h"

// ofstd includes
#include "dcmtk/ofstd/oflist.h"
#include "dcmtk/ofstd/ofstd.h"
#include "dcmtk/ofstd/ofstream.h"
#include "dcmtk/ofstd/offile.h"      /* for class OFFile */
#include "dcmtk/ofstd/ofmemstream.h" /* OFMemoryBufferStreamBuf */

// dcmdata includes
#include "dcmtk/dcmdata/dcdatset.h" /* for class DcmDataset */
#include "dcmtk/dcmdata/dcdeftag.h" /* for tag constants */
#include "dcmtk/dcmdata/dcovlay.h"  /* for class DcmOverlayData */
#include "dcmtk/dcmdata/dcpixseq.h" /* for class DcmPixelSequence */
#include "dcmtk/dcmdata/dcpxitem.h" /* for class DcmPixelItem */
#include "dcmtk/dcmdata/dcuid.h"    /* for dcmGenerateUniqueIdentifer()*/
#include "dcmtk/dcmdata/dcvrcs.h"   /* for class DcmCodeString */
#include "dcmtk/dcmdata/dcvrds.h"   /* for class DcmDecimalString */
#include "dcmtk/dcmdata/dcvrlt.h"   /* for class DcmLongText */
#include "dcmtk/dcmdata/dcvrst.h"   /* for class DcmShortText */
#include "dcmtk/dcmdata/dcvrus.h"   /* for class DcmUnsignedShort */
#include "dcmtk/dcmdata/dcswap.h"   /* for swapIfNecessary */

// dcmjpls includes
#include "dcmtk/dcmjp2k/djcparam.h" /* for class DJ2KCodecParameter */
#include "dcmtk/dcmjp2k/djrparam.h" /* for class D2RepresentationParameter */
#include "dcmtk/dcmjp2k/dj2kutil.h"

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h" /* for class DicomImage */

#include "jp2kengine.h"

BEGIN_EXTERN_C
#ifdef HAVE_FCNTL_H
#include <fcntl.h> /* for O_RDONLY */
#endif
#ifdef HAVE_SYS_TYPES_H
#include <sys/types.h> /* required for sys/stat.h */
#endif
#ifdef HAVE_SYS_STAT_H
#include <sys/stat.h> /* for stat, fstat */
#endif
END_EXTERN_C

// JPEG2000 engine
#include "jp2kengine.h"


E_TransferSyntax DJ2KLosslessEncoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000LosslessOnly;
}

E_TransferSyntax DJ2KNearLosslessEncoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000;
}

E_TransferSyntax DJPXLosslessEncoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000MulticomponentLosslessOnly;
}

E_TransferSyntax DJPXNearLosslessEncoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000Multicomponent;
}

E_TransferSyntax DHTJ2KEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000;
}

E_TransferSyntax DHTJ2KLosslessCompressionEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly;
}

E_TransferSyntax DHTJ2KLosslessOnlyEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000LosslessOnly;
}
// --------------------------------------------------------------------------

DJ2KEncoderBase::DJ2KEncoderBase() : DcmCodec()
{
}


DJ2KEncoderBase::~DJ2KEncoderBase()
{
}


OFBool DJ2KEncoderBase::canChangeCoding(const E_TransferSyntax oldRepType, const E_TransferSyntax newRepType) const
{
    // this codec only handles conversion from uncompressed to JPEG-2000.
    DcmXfer oldRep(oldRepType);
    return (oldRep.usesNativeFormat() && (newRepType == supportedTransferSyntax()));
}

Uint16 DJ2KEncoderBase::decodedBitsAllocated(Uint16 /* bitsAllocated */, Uint16 /* bitsStored */) const
{
    return 0;
}

OFCondition DJ2KEncoderBase::decode(const DcmRepresentationParameter* /* fromRepParam */,
    DcmPixelSequence* /* pixSeq */,
    DcmPolymorphOBOW& /* uncompressedPixelData */,
    const DcmCodecParameter* /* cp */,
    const DcmStack& /* objStack */,
    OFBool& /* removeOldRep */) const
{
    // we are an encoder only
    return EC_IllegalCall;
}


OFCondition DJ2KEncoderBase::decodeFrame(const DcmRepresentationParameter* /* fromParam */,
    DcmPixelSequence* /* fromPixSeq */,
    const DcmCodecParameter* /* cp */,
    DcmItem* /* dataset */,
    Uint32 /* frameNo */,
    Uint32& /* startFragment */,
    void* /* buffer */,
    Uint32 /* bufSize */,
    OFString& /* decompressedColorModel */) const
{
    // we are an encoder only
    return EC_IllegalCall;
}


OFCondition DJ2KEncoderBase::encode(const E_TransferSyntax /* fromRepType */,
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

/* подсчёт рекомендуемого размера начального буфера для скомпрессированных данных
 * Конфигурация кадра | Тип сжатия | Рекомендуемый размер буфера
 * 8-бит, 1 канал     | Любой      | S_raw
 * 8-бит, 3 канала    | Lossy      | S_raw / 4
 * 8-бит, 3 канала    | Lossless   | S_raw / 1.5
 * 12-бит, 1 канал    | Lossy      | S_raw / 5
 * 12-бит, 1 канал    | Lossless   | S_raw / 1.8
 * 12-бит, 3 канал    | Lossy      | S_raw / 5
 * 12-бит, 3 канал    | Lossless   | S_raw / 1.5
 * 16-бит, 1-3 канала | Lossy      | S_raw / 6
 * 16-бит, 1-3 канала | Lossless   | S_raw / 1.3
 */
static uint64_t calcInitialCodestreamBufSize(
    uint64_t frame_raw_size, unsigned int depth, unsigned int samplesPerPixel, bool losslessProcess)
{
    uint64_t frame_compressed_initial_buf_size = 0;

    // используем целочисленные операции так как размер данных окна < 32 бит
    if (depth <= 8)
    {
        if (samplesPerPixel == 1)
        {
            frame_compressed_initial_buf_size = frame_raw_size;
        }
        else
        {
            if (losslessProcess)
            {
                frame_compressed_initial_buf_size = (frame_raw_size * 2) / 3;
            }
            else
            {
                frame_compressed_initial_buf_size = frame_raw_size / 4;
            }
        }
    }
    else if (depth <= 12)
    {
        if (samplesPerPixel == 1)
        {
            frame_compressed_initial_buf_size = losslessProcess ? (frame_raw_size * 5) / 9 : frame_raw_size / 5;
        }
        else
        {
            frame_compressed_initial_buf_size = losslessProcess ? (frame_raw_size * 2) / 3 : frame_raw_size / 5;
        }
    }
    else
    {
        frame_compressed_initial_buf_size = losslessProcess ? (frame_raw_size * 4) / 5 : frame_raw_size / 6;
    }

    // добавляем для заголовков
    frame_compressed_initial_buf_size += 128 * 1024;

    return frame_compressed_initial_buf_size;
}

OFCondition DJ2KEncoderBase::encode(const Uint16* pixelData,
    const Uint32 length,
    const DcmRepresentationParameter* toRepParam,
    DcmPixelSequence*& pixSeq,
    const DcmCodecParameter* cp,
    DcmStack& objStack,
    OFBool& removeOldRep) const
{
    OFCondition result = EC_Normal;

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

    // assume we can cast the codec and representation parameters to what we need
    const DJ2KCodecParameter* djcp = OFreinterpret_cast(const DJ2KCodecParameter*, cp);
    const DJ2KRepresentationParameter* djrp = OFreinterpret_cast(const DJ2KRepresentationParameter*, toRepParam);
    DJ2KRepresentationParameter djspl(1.0, OFTrue);
    if (!djrp)
        djrp = &djspl;

    double compressionRatio = 0.0;

    if (supportedTransferSyntax() == EXS_JPEG2000LosslessOnly
        || supportedTransferSyntax() == EXS_HighThroughputJPEG2000LosslessOnly
        || supportedTransferSyntax() == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly || djrp->useLosslessProcess())
    {
        compressionRatio = 1.0;
        result = waveletEncode(pixelData, length, dataset, djrp, pixSeq, djcp, OFTrue, compressionRatio);
    }
    else
    {
        compressionRatio = djrp->getcompressionRatio();
        result = waveletEncode(pixelData, length, dataset, djrp, pixSeq, djcp, OFFalse, compressionRatio);
    }

    // the following operations do not affect the Image Pixel Module
    // but other modules such as SOP Common.  We only perform these
    // changes if we're on the main level of the dataset,
    // which should always identify itself as dataset, not as item.
    if (result.good() && dataset->ident() == EVR_dataset)
    {
        if (result.good())
        {
            if (supportedTransferSyntax() == EXS_JPEG2000LosslessOnly
                || supportedTransferSyntax() == EXS_HighThroughputJPEG2000LosslessOnly || djrp->useLosslessProcess())
            {
                // lossless process - create new UID if mode is EUC_always or if we're converting to Secondary Capture
                if (djcp->getConvertToSC() || (djcp->getUIDCreation() == EJ2KUC_always))
                    result = DcmCodec::newInstance(dataset, "DCM", "121320", "Uncompressed predecessor");
            }
            else
            {
                // lossy process - create new UID unless mode is EUC_never and we're not converting to Secondary Capture
                if (djcp->getConvertToSC() || (djcp->getUIDCreation() != EJ2KUC_never))
                    result = DcmCodec::newInstance(dataset, "DCM", "121320", "Uncompressed predecessor");

                // update image type
                if (result.good())
                    result = DcmCodec::updateImageType(dataset);

                // update derivation description
                if (result.good())
                    result = updateDerivationDescription(dataset, djrp, compressionRatio);

                // update lossy compression ratio
                if (result.good())
                    result = updateLossyCompressionRatio(dataset, compressionRatio);
            }
        }

        // convert to Secondary Capture if requested by user.
        // This method creates a new SOP class UID, so it should be executed
        // after the call to newInstance() which creates a Source Image Sequence.
        if (result.good() && djcp->getConvertToSC())
            result = DcmCodec::convertToSecondaryCapture(dataset);
    }

    return result;
}


OFCondition DJ2KEncoderBase::determineDecompressedColorModel(const DcmRepresentationParameter* /* fromParam */,
    DcmPixelSequence* /* fromPixSeq */,
    const DcmCodecParameter* /* cp */,
    DcmItem* /* dataset */,
    OFString& /* decompressedColorModel */) const
{
    return EC_IllegalCall;
}


OFCondition DJ2KEncoderBase::adjustOverlays(DcmItem* dataset, DicomImage& image) const
{
    if (dataset == NULL)
        return EC_IllegalCall;

    unsigned int overlayCount = image.getOverlayCount();
    if (overlayCount > 0)
    {
        Uint16 group = 0;
        DcmStack stack;
        unsigned long bytesAllocated = 0;
        Uint8* buffer = NULL;
        unsigned int width = 0;
        unsigned int height = 0;
        unsigned long frames = 0;
        DcmElement* elem = NULL;
        OFCondition result = EC_Normal;

        // adjust overlays (prior to grayscale compression)
        for (unsigned int i = 0; i < overlayCount; i++)
        {
            // check if current overlay is embedded in pixel data
            group = OFstatic_cast(Uint16, image.getOverlayGroupNumber(i));
            stack.clear();
            if ((dataset->search(DcmTagKey(group, 0x3000), stack, ESM_fromHere, OFFalse)).bad())
            {
                // separate Overlay Data not found. Assume overlay is embedded.
                bytesAllocated = image.create6xxx3000OverlayData(buffer, i, width, height, frames);
                if (bytesAllocated > 0)
                {
                    elem = new DcmOverlayData(DcmTagKey(group, 0x3000));  // DCM_OverlayData
                    if (elem)
                    {
                        result = elem->putUint8Array(buffer, bytesAllocated);
                        delete[] buffer;
                        if (result.good())
                        {
                            dataset->insert(elem, OFTrue /*replaceOld*/);
                            // DCM_OverlayBitsAllocated
                            result = dataset->putAndInsertUint16(DcmTagKey(group, 0x0100), 1);
                            // DCM_OverlayBitPosition
                            if (result.good())
                                result = dataset->putAndInsertUint16(DcmTagKey(group, 0x0102), 0);
                        }
                        else
                        {
                            delete elem;
                            return result;
                        }
                    }
                    else
                    {
                        delete[] buffer;
                        return EC_MemoryExhausted;
                    }
                }
                else
                    return EC_IllegalCall;
            }
        }
    }
    return EC_Normal;
}

OFCondition DJ2KEncoderBase::updateLossyCompressionRatio(DcmItem* dataset, double ratio) const
{
    if (dataset == NULL)
        return EC_IllegalCall;

    // set Lossy Image Compression to "01" (see DICOM part 3, C.7.6.1.1.5)
    OFCondition result = dataset->putAndInsertString(DCM_LossyImageCompression, "01");
    if (result.bad())
        return result;

    // set Lossy Image Compression Ratio
    OFString s;
    const char* oldRatio = NULL;
    if ((dataset->findAndGetString(DCM_LossyImageCompressionRatio, oldRatio)).good() && oldRatio)
    {
        s = oldRatio;
        s += "\\";
    }

    // append lossy compression ratio
    char buf[64];
    OFStandard::ftoa(buf, sizeof(buf), ratio, OFStandard::ftoa_uppercase, 0, 5);
    s += buf;

    result = dataset->putAndInsertString(DCM_LossyImageCompressionRatio, s.c_str());
    if (result.bad())
        return result;

    // count VM of lossy image compression ratio
    size_t i;
    size_t s_vm = 0;
    size_t s_sz = s.size();
    for (i = 0; i < s_sz; ++i)
        if (s[i] == '\\')
            ++s_vm;

    // set Lossy Image Compression Method
    const char* oldMethod = NULL;
    OFString m;
    if ((dataset->findAndGetString(DCM_LossyImageCompressionMethod, oldMethod)).good() && oldMethod)
    {
        m = oldMethod;
        m += "\\";
    }

    // count VM of lossy image compression method
    size_t m_vm = 0;
    size_t m_sz = m.size();
    for (i = 0; i < m_sz; ++i)
        if (m[i] == '\\')
            ++m_vm;

    // make sure that VM of Compression Method is not smaller than  VM of Compression Ratio
    while (m_vm++ < s_vm)
        m += "\\";

    m += "ISO_14495_1";
    return dataset->putAndInsertString(DCM_LossyImageCompressionMethod, m.c_str());
}


OFCondition DJ2KEncoderBase::updateDerivationDescription(
    DcmItem* dataset, const DJ2KRepresentationParameter* djrp, double ratio) const
{
    OFString derivationDescription;
    char buf[64];

    derivationDescription = "JPEG-2000 lossy compression, ratio ";
    OFStandard::ftoa(buf, sizeof(buf), ratio, OFStandard::ftoa_uppercase, 0, 5);
    derivationDescription += buf;

    // append old Derivation Description, if any
    const char* oldDerivation = NULL;
    if ((dataset->findAndGetString(DCM_DerivationDescription, oldDerivation)).good() && oldDerivation)
    {
        derivationDescription += " [";
        derivationDescription += oldDerivation;
        derivationDescription += "]";
        if (derivationDescription.length() > 1024)
        {
            // ST is limited to 1024 characters, cut off tail
            derivationDescription.erase(1020);
            derivationDescription += "...]";
        }
    }

    OFCondition result = dataset->putAndInsertString(DCM_DerivationDescription, derivationDescription.c_str());
    if (result.good())
        result = DcmCodec::insertCodeSequence(dataset, DCM_DerivationCodeSequence, "DCM", "113040", "Lossy Compression");
    return result;
}

OFCondition DJ2KEncoderBase::waveletEncode(const Uint16* pixelData,
    const Uint32 length,
    DcmItem* dataset,
    const DJ2KRepresentationParameter* djrp,
    DcmPixelSequence*& pixSeq,
    const DJ2KCodecParameter* djcp,
    OFBool losslessProcess,
    double& compressionRatio) const
{
    //  compressionRatio = 0.0; // initialize if something goes wrong

    // determine a few image properties
    OFBool monochromeMode = OFTrue;
    Uint16 bitsAllocated = 0;

    OFCondition result = dataset->findAndGetUint16(DCM_BitsAllocated, bitsAllocated);
    if (result.bad())
        return result;

    EP_Interpretation photometricInterpretation = DcmJp2kHelper::getPhotometricInterpretation((DcmItem*) dataset);
    switch (photometricInterpretation)
    {
        case EPI_Monochrome1:
        case EPI_Monochrome2:
            // monochrome image
            monochromeMode = OFTrue;
            break;
        case EPI_PaletteColor:
        case EPI_RGB:
        case EPI_HSV:
        case EPI_ARGB:
        case EPI_CMYK:
        case EPI_YBR_RCT:
        case EPI_YBR_ICT:
        case EPI_YBR_Partial_422:
            // color image except YCbCr which receives special treatment
            monochromeMode = OFFalse;
            break;
        case EPI_YBR_Full:
        case EPI_YBR_Full_422:
            // YCbCr color image
            monochromeMode = OFFalse;
            break;
        case EPI_Unknown:
        case EPI_Missing:
            // unknown color model - bail out
            return EC_J2KUnsupportedPhotometricInterpretation;
    }

    Uint16 pixelRepresentation = 0;
    result = dataset->findAndGetUint16(DCM_PixelRepresentation, pixelRepresentation);
    if (result.bad())
        return result;

    DcmPixelSequence* pixelSequence = NULL;
    DcmPixelItem* offsetTable = NULL;

    // ignore modality transformation (rescale slope/intercept or LUT) stored in the dataset
    unsigned long flags = CIF_IgnoreModalityTransformation;
    // don't convert YCbCr (Full and Full 4:2:2) color images to RGB
    //  flags |= CIF_KeepYCbCrColorModel;
    // Don't optimize memory usage, but keep using the same bitsAllocated.
    // Without this, the DICOM and the JPEG-LS value for bitsAllocated could
    // differ and the decoder would error out.
    flags |= CIF_UseAbsolutePixelRange;

    DicomImage* dimage = new DicomImage(dataset, EXS_LittleEndianImplicit, flags);  // read all frames
    if (dimage == NULL)
        return EC_MemoryExhausted;
    if (dimage->getStatus() != EIS_Normal)
    {
        delete dimage;
        return EC_IllegalCall;
    }

    // create overlay data for embedded overlays
    result = adjustOverlays(dataset, *dimage);

    // determine number of bits per sample
    int bitsPerSample = dimage->getDepth();
    if (result.good() && (bitsPerSample > 16))
        result = EC_J2KUnsupportedBitDepth;

    // create initial pixel sequence
    if (result.good())
    {
        pixelSequence = new DcmPixelSequence(DcmTag(DCM_PixelData, EVR_OB));
        if (pixelSequence == NULL)
            result = EC_MemoryExhausted;
        else
        {
            // create empty offset table
            offsetTable = new DcmPixelItem(DcmTag(DCM_Item, EVR_OB));
            if (offsetTable == NULL)
                result = EC_MemoryExhausted;
            else
                pixelSequence->insert(offsetTable);
        }
    }

    DcmOffsetList offsetList;
    unsigned long compressedSize = 0;
    unsigned long compressedFrameSize = 0;
    double uncompressedSize = 0.0;

    Uint16 samplesPerPixel = 0;
    if ((dataset->findAndGetUint16(DCM_SamplesPerPixel, samplesPerPixel)).bad())
        samplesPerPixel = 1;

    Uint16 imagePlanarConfiguration = 0;
    if ((dataset->findAndGetUint16(DCM_PlanarConfiguration, imagePlanarConfiguration)).bad())
        imagePlanarConfiguration = 0;

    // render and compress each frame
    if (result.good())
    {
        unsigned long frameCount = dimage->getFrameCount();

        // compute original image size in bytes, ignoring any padding bits.
        uncompressedSize = dimage->getWidth() * dimage->getHeight() * bitsPerSample * frameCount * samplesPerPixel / 8.0;

        for (unsigned long i = 0; (i < frameCount) && (result.good()); ++i)
        {
            // compress frame
            DCMJP2K_INFO("Encoding frame " << (i + 1) << " of " << frameCount);
            result = compressFrame(pixelSequence,
                dimage,
                imagePlanarConfiguration,
                offsetList,
                compressedFrameSize,
                djcp,
                i,
                losslessProcess,
                compressionRatio);

            compressedSize += compressedFrameSize;
        }
    }

    // store pixel sequence if everything went well.
    if (result.good())
        pixSeq = pixelSequence;
    else
    {
        delete pixelSequence;
        pixSeq = NULL;
    }

    // create offset table
    if ((result.good()) && (djcp->getCreateOffsetTable()))
    {
        result = offsetTable->createOffsetTable(offsetList);
    }

    if (result.good())
    {
        if (monochromeMode)
            dataset->findAndDeleteElement(DCM_PlanarConfiguration);
        else
            result = dataset->putAndInsertUint16(DCM_PlanarConfiguration, 0);
    }

    if (!monochromeMode && result.good())
    {
        dataset->findAndDeleteElement(DCM_SmallestImagePixelValue);
        dataset->findAndDeleteElement(DCM_LargestImagePixelValue);
        dataset->findAndDeleteElement(DCM_RedPaletteColorLookupTableDescriptor);
        dataset->findAndDeleteElement(DCM_GreenPaletteColorLookupTableDescriptor);
        dataset->findAndDeleteElement(DCM_BluePaletteColorLookupTableDescriptor);
        dataset->findAndDeleteElement(DCM_RedPaletteColorLookupTableData);
        dataset->findAndDeleteElement(DCM_GreenPaletteColorLookupTableData);
        dataset->findAndDeleteElement(DCM_BluePaletteColorLookupTableData);
        dataset->findAndDeleteElement(DCM_PixelPaddingValue);
        dataset->findAndDeleteElement(DCM_SmallestPixelValueInSeries);
        dataset->findAndDeleteElement(DCM_LargestPixelValueInSeries);
        dataset->findAndDeleteElement(DCM_PaletteColorLookupTableUID);
        dataset->findAndDeleteElement(DCM_SegmentedRedPaletteColorLookupTableData);
        dataset->findAndDeleteElement(DCM_SegmentedGreenPaletteColorLookupTableData);
        dataset->findAndDeleteElement(DCM_SegmentedBluePaletteColorLookupTableData);

        // we convert all images to RGB jpeg-2000 output
        dataset->putAndInsertString(DCM_PhotometricInterpretation, (compressionRatio <= 1.0) ? "YBR_RCT" : "YBR_ICT");
        dataset->putAndInsertUint16(DCM_SamplesPerPixel, 3);
        dataset->putAndInsertUint16(DCM_PixelRepresentation, 0);
    }

    // adapt attributes in image pixel module
    if (result.good())
    {
        // adjustments needed for both color and monochrome
        if (bitsPerSample > 8)
            result = dataset->putAndInsertUint16(DCM_BitsAllocated, 16);
        else
            result = dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
        if (result.good())
            result = dataset->putAndInsertUint16(DCM_BitsStored, bitsPerSample);
        if (result.good())
            result = dataset->putAndInsertUint16(DCM_HighBit, bitsPerSample - 1);
    }

    if (compressedSize > 0)
        compressionRatio = uncompressedSize / compressedSize;
    delete dimage;

    return result;
}

OFCondition DJ2KEncoderBase::compressFrame(DcmPixelSequence* pixelSequence,
    DicomImage* dimage,
    Uint16 imagePlanarConfiguration,
    DcmOffsetList& offsetList,
    unsigned long& compressedSize,
    const DJ2KCodecParameter* djcp,
    Uint32 frame,
    OFBool losslessProcess,
    double compressionRatio) const
{
    if (dimage == NULL)
        return EC_IllegalCall;

    // access essential image parameters
    unsigned long width = dimage->getWidth();
    unsigned long height = dimage->getHeight();
    int depth = dimage->getDepth();
    if ((depth < 1) || (depth > 16))
        return EC_J2KUnsupportedBitDepth;

    Uint32 fragmentSize = djcp->getFragmentSize();

    const DiPixel* dinter = dimage->getInterData();
    if (dinter == NULL)
        return EC_IllegalCall;

    // There should be no other possibilities
    int samplesPerPixel = dinter->getPlanes();
    if (samplesPerPixel != 1 && samplesPerPixel != 3)
        return EC_IllegalCall;

    // get pointer to internal raw representation of image data
    const void* draw = dinter->getData();
    if (draw == NULL)
        return EC_IllegalCall;

    EP_Representation dpr = dinter->getRepresentation();
    OFBool isSigned = (dpr == EPR_Sint8) || (dpr == EPR_Sint16) || (dpr == EPR_Sint32);
    OFCondition result = EC_Normal;
    uint8_t bytesPerSample = depth > 8 ? 2 : 1;

    uint64_t plane_size = static_cast<uint64_t>(width) * height * bytesPerSample;
    std::vector<std::span<const std::byte>> planes;

    if (samplesPerPixel > 1)
    {
        // for color images, dinter->getData() returns a pointer to an array
        // of pointers pointing to the real plane data
        const std::byte* const* draw_array = static_cast<const std::byte* const*>(draw);
        for (auto p = 0; p < samplesPerPixel; ++p)
        {
            planes.emplace_back(draw_array[p] + plane_size * frame, plane_size);
        }
    }
    else
    {
        // for monochrome images, dinter->getData() directly returns a pointer
        // to the single monochrome plane.
        planes.emplace_back(static_cast<const std::byte*>(draw) + plane_size * frame, plane_size);
    }

    EP_Interpretation colorModel = dimage->getPhotometricInterpretation();
    somi::jp2kEncodeBufferFmt fmt;
    E_TransferSyntax xfer_ = supportedTransferSyntax();

    if (xfer_ == EXS_HighThroughputJPEG2000 || xfer_ == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly
        || xfer_ == EXS_HighThroughputJPEG2000LosslessOnly)
    {
        fmt = somi::jp2kEncodeBufferFmt::htj2k;
    }
    else if (!(xfer_ == EXS_JPEG2000LosslessOnly || xfer_ == EXS_JPEG2000))
    {
        // EXS_JPEG2000MulticomponentLosslessOnly or EXS_JPEG2000Multicomponent
        fmt = somi::jp2kEncodeBufferFmt::jp2;
    }
    else
    {
        // EXS_JPEG2000LosslessOnly or EXS_JPEG2000
        fmt = somi::jp2kEncodeBufferFmt::j2k;
    }

    // полный размер кадра в свежем виде
    uint64_t frame_raw_size = plane_size * samplesPerPixel;
    // начальный размер буфера для скомпрессированных данных
    uint64_t frame_compressed_initial_buf_size
        = calcInitialCodestreamBufSize(frame_raw_size, depth, samplesPerPixel, losslessProcess);

    // используем дельту 4МБ если не хватит размера буфера
    OFMemoryBufferOutputStream stream(frame_compressed_initial_buf_size, 4 * 1024 * 1024);

    result = somi::jp2kEncodeBuffer(width,
        height,
        depth,
        isSigned,
        bytesPerSample,
        colorModel,
        imagePlanarConfiguration == 1 ? somi::DataLayout::Planar : somi::DataLayout::Interleaved,
        planes,
        fmt,
        losslessProcess,
        compressionRatio,
        stream);

    if (result.good())
    {
        compressedSize = stream.size();
        result = pixelSequence->storeCompressedFrame(
            offsetList, reinterpret_cast<Uint8*>(const_cast<char*>(stream.data())), stream.size(), fragmentSize);
    }

    return result;
}
