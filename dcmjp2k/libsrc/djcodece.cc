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

// dcmjp2k includes
#include "dcmtk/dcmjp2k/djcparam.h" /* for class DJ2KCodecParameter */
#include "dcmtk/dcmjp2k/djrparam.h" /* for class D2RepresentationParameter */
#include "dcmtk/dcmjp2k/dj2kutil.h"

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h" /* for class DicomImage */
#include "dcmtk/dcmjp2k/invocable.h" /* for somi::scope_guard */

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

E_TransferSyntax DJ2KEncoder::supportedTransferSyntax() const
{
    return EXS_JPEG2000;
}

E_TransferSyntax DHTJ2KLosslessEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000LosslessOnly;
}

E_TransferSyntax DHTJ2KLosslessRPCLEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly;
}

E_TransferSyntax DHTJ2KEncoder::supportedTransferSyntax() const
{
    return EXS_HighThroughputJPEG2000;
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
    DJ2KRepresentationParameter defRep;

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
    double compressionRatio = 0.0;

    if (!djrp)
        djrp = &defRep;

    if (supportedTransferSyntax() == EXS_JPEG2000LosslessOnly
        || supportedTransferSyntax() == EXS_HighThroughputJPEG2000LosslessOnly
        || supportedTransferSyntax() == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly || djrp->useLosslessProcess())
    {
        compressionRatio = 1.0;
        result = jpeg2000Encode(pixelData, length, dataset, djrp, pixSeq, djcp, OFTrue, compressionRatio);
    }
    else
    {
        // irreversible lossy mode
        result = jpeg2000Encode(pixelData, length, dataset, djrp, pixSeq, djcp, OFFalse, compressionRatio);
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
                || supportedTransferSyntax() == EXS_HighThroughputJPEG2000LosslessOnly
                || supportedTransferSyntax() == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly
                || djrp->useLosslessProcess())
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

OFCondition DJ2KEncoderBase::jpeg2000Encode(const Uint16* pixelData,
    const Uint32 length,
    DcmItem* dataset,
    const DJ2KRepresentationParameter* djrp,
    DcmPixelSequence*& pixSeq,
    const DJ2KCodecParameter* djcp,
    OFBool losslessProcess,
    double& compressionRatio) const
{
    compressionRatio = 0.0;  // initialize if something goes wrong

    // determine a few image properties
    OFString sPhotometricInterpretation;
    Uint16 bitsAllocated = 0;
    OFCondition result = dataset->findAndGetOFString(DCM_PhotometricInterpretation, sPhotometricInterpretation);
    if (result.good())
        result = dataset->findAndGetUint16(DCM_BitsAllocated, bitsAllocated);
    if (result.bad())
        return result;

    // читаем фотометрические данные пикселей, мы будем обрабатывать любые для которых сможет сконструироваться DicomImage
    EP_Interpretation photometricInterpretation = DcmJp2kHelper::getPhotometricInterpretation(sPhotometricInterpretation);

    if (photometricInterpretation == EPI_Unknown)
    {
        return EC_J2KUnsupportedPhotometricInterpretation;
    }

    E_TransferSyntax xfer_ = supportedTransferSyntax();
    J2K_PaletteColorTransform paletteColorTransform = djcp->getPaletteColorTransform();
    if (photometricInterpretation == EPI_PaletteColor && paletteColorTransform == EJ2PC_compress_indexes
        && xfer_ != EXS_JPEG2000LosslessOnly)
    {
        // выбранный режим обработки "PALETTE COLOR" не совместим со сжатием с потерей качества
        return EC_J2KUnsupportedPhotometricInterpretation;
    }

    // Check if image is 1..16 bits/sample, bail out otherwise.
    // We check the value of BitsStored, which is not affected by any transformation such as MLUT.
    Uint16 bitsStored = 0;
    result = dataset->findAndGetUint16(DCM_BitsStored, bitsStored);
    if (result.bad())
        return result;

    if (bitsStored > 16)
    {
        DCMJP2K_WARN("cannot compress image with " << bitsStored << " bits/sample");
        return EC_J2KUnsupportedBitDepth;
    }
    if (bitsStored < 1)
    {
        DCMJP2K_WARN("cannot compress image with " << bitsStored << " bit/sample");
        return EC_J2KUnsupportedBitDepth;
    }

    unsigned long compressedSize = 0;
    unsigned long uncompressedSize = 0;

    if (photometricInterpretation == EPI_PaletteColor
        && (paletteColorTransform == EJ2PC_compress_indexes
            || (paletteColorTransform == EJ2PC_auto && xfer_ == EXS_JPEG2000LosslessOnly)))
    {
        // отдельная ветка для обработки PALETTE COLOR картинок
        // если условия и конфигурация позволяет то мы сжимаем пиксели (индексы в таблицах палитры) как монохромное изображение
        // смотри DICOM PS3.5, Section 8.2.4 (JPEG 2000 Image Compression)
        Uint16 bitsAllocated = 0;
        Uint16 bitsStored = 0;
        Uint16 imageHighBit = 0;
        Uint16 bytesAllocated = 0;
        Uint16 samplesPerPixel = 0;
        Uint16 columns = 0;
        Uint16 rows = 0;
        Sint32 numberOfFrames = 1;
        OFBool byteSwapped = OFFalse;  // true if we have byte-swapped the original pixel data

        result = dataset->findAndGetUint16(DCM_BitsAllocated, bitsAllocated);
        if (result.bad())
            return result;
        result = dataset->findAndGetUint16(DCM_BitsStored, bitsStored);
        if (result.bad())
            return result;
        result = dataset->findAndGetUint16(DCM_HighBit, imageHighBit);
        if (result.bad())
            return result;
        result = dataset->findAndGetUint16(DCM_SamplesPerPixel, samplesPerPixel);
        if (result.bad())
            return result;
        result = dataset->findAndGetUint16(DCM_Columns, columns);
        if (result.bad())
            return result;
        result = dataset->findAndGetUint16(DCM_Rows, rows);
        if (result.bad())
            return result;

        result = dataset->findAndGetSint32(DCM_NumberOfFrames, numberOfFrames);
        if (result.bad() || numberOfFrames < 1)
            numberOfFrames = 1;

        if (samplesPerPixel != 1)
            return EC_J2KCodecUnsupportedImageType;

        if (bitsAllocated <= 8)
        {
            bytesAllocated = 1;
        }
        else if (bitsAllocated <= 16)
        {
            bytesAllocated = 2;
        }
        else if (bitsAllocated <= 32)
        {
            bytesAllocated = 4;
        }
        else
            return EC_J2KUnsupportedBitDepthForTransform;

        if (bitsStored < 1 || bitsStored > bitsAllocated || (bitsStored % 8 != 0))
            return EC_J2KCodecUnsupportedImageType;

        if (imageHighBit != (bitsStored - 1))
            return EC_J2KCodecUnsupportedImageType;

        // create initial pixel sequence
        DcmPixelSequence* pixelSequence = new DcmPixelSequence(DCM_PixelSequenceTag);
        if (pixelSequence == NULL)
            return EC_MemoryExhausted;

        somi::scope_guard pxlseq_guard(
            [&pixelSequence]()
            {
                delete pixelSequence;
            });

        // create empty offset table
        DcmPixelItem* offsetTable = new DcmPixelItem(DCM_PixelItemTag);
        if (offsetTable == NULL)
            return EC_MemoryExhausted;

        pixelSequence->insert(offsetTable);

        DcmOffsetList offsetList;
        unsigned long compressedFrameSize = 0;

        // byte swap pixel data to little endian if bits allocate is 8
        if ((gLocalByteOrder == EBO_BigEndian) && (bitsAllocated == 8))
        {
            swapIfNecessary(EBO_LittleEndian,
                gLocalByteOrder,
                OFstatic_cast(void*, OFconst_cast(Uint16*, pixelData)),
                length,
                sizeof(Uint16));
            byteSwapped = OFTrue;
        }

        // создаём охранника который на выходе вернёт входные данные в исходное состояние
        somi::scope_guard swap_guard(
            [byteSwapped, pixelData, length]()
            {
                // byte swap pixel data back to local endian if necessary
                if (byteSwapped)
                {
                    swapIfNecessary(gLocalByteOrder,
                        EBO_LittleEndian,
                        OFstatic_cast(void*, OFconst_cast(Uint16*, pixelData)),
                        length,
                        sizeof(Uint16));
                }
            });

        unsigned long frameCount = OFstatic_cast(unsigned long, numberOfFrames);
        unsigned long frameSize = columns * rows * samplesPerPixel * bytesAllocated;
        const std::byte* framePointer = reinterpret_cast<const std::byte*>(pixelData);

        // compute original image size in bytes, ignoring any padding bits.
        uncompressedSize = frameSize * frameCount;

        // параметр length данной функции - в байтах!
        if (uncompressedSize > length)
        {
            // нехватает исходных данных
            return EC_J2KUncompressedBufferTooSmall;
        }

        // начальный размер буфера для скомпрессированных данных
        uint64_t frame_compressed_initial_buf_size
            = calcInitialCodestreamBufSize(frameSize, bitsStored, samplesPerPixel, losslessProcess);

        Uint32 fragmentSize = djcp->getFragmentSize();

        // инициализируем потоковый буфер памяти, мы будем использовать его для каждого окна
        // используем дельту 4МБ если не хватит размера буфера
        OFMemoryBufferOutputStream stream(frame_compressed_initial_buf_size, 4 * 1024 * 1024);

        for (unsigned long i = 0; i < frameCount; ++i)
        {
            // compress frame
            DCMJP2K_DEBUG("JPEG-2000 encoder processes frame " << (i + 1) << " of " << frameCount);

            J2K_CodecType codecType = EJ2CT_jpeg2000;
            J2K_Progression progressionOrder = EJ2O_progression_lrcp;
            J2K_OutputFormat fmt = EJ2O_format_j2k;

            Uint32 planeShift = 1;
            std::vector<std::span<const std::byte>> planes = { { framePointer, frameSize / bytesAllocated } };

            result = somi::jp2kEncodeBuffer(columns,
                rows,
                bitsAllocated,
                bitsStored,
                false,
                photometricInterpretation,
                planes,
                planeShift,
                codecType,
                progressionOrder,
                losslessProcess,
                compressionRatio,
                fmt,
                stream);

            if (result.bad())
                return result;

            compressedFrameSize = stream.size();
            result = pixelSequence->storeCompressedFrame(
                offsetList, reinterpret_cast<Uint8*>(const_cast<char*>(stream.data())), stream.size(), fragmentSize);

            if (result.bad())
                return result;

            compressedSize += compressedFrameSize;
            framePointer += frameSize;

            // сбрасываем состояние потока на начальные
            // reset не вызывает повторное распределение буфера памяти потока!
            stream.reset();
        }

        // это не нужно для Samples per Pixel = 1
        delete dataset->remove(DCM_PlanarConfiguration);

        // отдаём указатель вызывающему
        pixSeq = pixelSequence;
        // предотвращаем удаление
        pxlseq_guard.dismiss();
    }
    else
    {
        // ignore modality transformation (rescale slope/intercept or LUT) stored in the dataset
        unsigned long flags = CIF_IgnoreModalityTransformation;
        // don't convert YCbCr (Full and Full 4:2:2) color images to RGB
        flags |= CIF_KeepYCbCrColorModel;
        // Don't optimize memory usage, but keep using the same bitsAllocated.
        // Without this, the DICOM and the JPEG-2000 value for bitsAllocated could
        // differ and the decoder would error out.
        flags |= CIF_UseAbsolutePixelRange;

        DicomImage* dimage = new DicomImage(dataset, EXS_LittleEndianImplicit, flags);  // read all frames
        if (dimage == NULL)
            return EC_MemoryExhausted;

        somi::scope_guard dimage_guard(
            [dimage]()
            {
                delete dimage;
            });

        if (dimage->getStatus() != EIS_Normal)
            return EC_IllegalCall;

        // create overlay data for embedded overlays
        result = adjustOverlays(dataset, *dimage);
        if (result.bad())
            return result;

        Uint16 samplesPerPixel = 0;
        if ((dataset->findAndGetUint16(DCM_SamplesPerPixel, samplesPerPixel)).bad())
            samplesPerPixel = 1;

        // determine number of bits per sample
        int bitsPerSample = dimage->getDepth();

        // create initial pixel sequence
        DcmPixelSequence* pixelSequence = new DcmPixelSequence(DCM_PixelSequenceTag);
        if (pixelSequence == NULL)
            return EC_MemoryExhausted;

        somi::scope_guard pxlseq_guard(
            [&pixelSequence]()
            {
                delete pixelSequence;
            });

        // create empty offset table
        DcmPixelItem* offsetTable = new DcmPixelItem(DCM_PixelItemTag);
        if (offsetTable == NULL)
            return EC_MemoryExhausted;

        pixelSequence->insert(offsetTable);

        DcmOffsetList offsetList;
        unsigned long compressedFrameSize = 0;

        // render and compress each frame
        {
            unsigned long frameCount = dimage->getFrameCount();

            // compute original image size in bytes, ignoring any padding bits.
            uncompressedSize = dimage->getWidth() * dimage->getHeight() * bitsPerSample * frameCount * samplesPerPixel / 8;

            for (unsigned long i = 0; i < frameCount; ++i)
            {
                // compress frame
                DCMJP2K_DEBUG("JPEG-2000 encoder processes frame " << (i + 1) << " of " << frameCount);
                result = compressFrame(pixelSequence,
                    dimage,
                    offsetList,
                    compressedFrameSize,
                    djcp,
                    djrp,
                    i,
                    losslessProcess,
                    djrp->getCompressionRatio());

                if (result.bad())
                    return result;

                compressedSize += compressedFrameSize;
            }
        }

        // create offset table
        if (djcp->getCreateOffsetTable())
        {
            result = offsetTable->createOffsetTable(offsetList);
            if (result.bad())
                return result;
        }

        // adapt attributes in image pixel module
        {
            // adjustments needed for both color and monochrome
            if (bitsPerSample > 8)
                result = dataset->putAndInsertUint16(DCM_BitsAllocated, 16);
            else
                result = dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
            if (result.bad())
                return result;
            result = dataset->putAndInsertUint16(DCM_BitsStored, OFstatic_cast(Uint16, bitsPerSample));
            if (result.bad())
                return result;
            result = dataset->putAndInsertUint16(DCM_HighBit, OFstatic_cast(Uint16, (bitsPerSample - 1)));
            if (result.bad())
                return result;
            if (samplesPerPixel > 1)
            {
                // для YBR_FULL оставляем всё как есть
                if (photometricInterpretation != EPI_YBR_Full)
                {
                    result = dataset->putAndInsertUint16(DCM_PlanarConfiguration, 0);
                    if (result.bad())
                        return result;
                    result
                        = dataset->putAndInsertString(DCM_PhotometricInterpretation, losslessProcess ? "YBR_RCT" : "YBR_ICT");
                    if (result.bad())
                        return result;
                }
            }
            else
            {
                // this is monochrome
                delete dataset->remove(DCM_PlanarConfiguration);
            }

            if (photometricInterpretation == EPI_PaletteColor)
            {
                // RGB данные были получены из палитрованной картинки, таблицы уже не нужны
                delete dataset->remove(DCM_AlphaPaletteColorLookupTableDescriptor);
                delete dataset->remove(DCM_AlphaPaletteColorLookupTableData);
                delete dataset->remove(DCM_RedPaletteColorLookupTableDescriptor);
                delete dataset->remove(DCM_RedPaletteColorLookupTableData);
                delete dataset->remove(DCM_GreenPaletteColorLookupTableDescriptor);
                delete dataset->remove(DCM_GreenPaletteColorLookupTableData);
                delete dataset->remove(DCM_BluePaletteColorLookupTableDescriptor);
                delete dataset->remove(DCM_BluePaletteColorLookupTableData);
            }
        }
        // отдаём указатель вызывающему
        pixSeq = pixelSequence;
        // предотвращаем удаление
        pxlseq_guard.dismiss();
    }

    if (compressedSize > 0)
        compressionRatio = static_cast<double>(uncompressedSize) / compressedSize;

    return EC_Normal;
}

OFCondition DJ2KEncoderBase::compressFrame(DcmPixelSequence* pixelSequence,
    DicomImage* dimage,
    DcmOffsetList& offsetList,
    unsigned long& compressedSize,
    const DJ2KCodecParameter* djcp,
    const DJ2KRepresentationParameter* djrp,
    Uint32 frame,
    OFBool losslessProcess,
    double compressionRatio) const
{
    if (dimage == NULL)
        return EC_IllegalCall;

    // access essential image parameters
    int width = dimage->getWidth();
    int height = dimage->getHeight();
    int depth = dimage->getDepth();
    if ((depth < 1) || (depth > 16))
        return EC_J2KUnsupportedBitDepth;

    Uint32 fragmentSize = djcp->getFragmentSize();

    const DiPixel* dinter = dimage->getInterData();
    if (dinter == NULL)
        return EC_IllegalCall;

    int samplesPerPixel = dinter->getPlanes();

    // get pointer to internal raw representation of image data
    const void* draw = dinter->getData();
    if (draw == NULL)
        return EC_IllegalCall;

    EP_Representation dpr = dinter->getRepresentation();
    OFBool isSigned = (dpr == EPR_Sint8) || (dpr == EPR_Sint16) || (dpr == EPR_Sint32);
    OFCondition result = EC_Normal;
    uint8_t bytesPerSample = depth > 8 ? 2 : 1;

    uint64_t plane_size = static_cast<uint64_t>(width) * height * bytesPerSample;
    Uint32 planeShift = 1;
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

    E_TransferSyntax xfer_ = supportedTransferSyntax();
    EP_Interpretation colorModel = dimage->getPhotometricInterpretation();
    J2K_Progression progressionOrder = djrp->getProgressionMode(xfer_);
    J2K_OutputFormat fmt = djrp->getOutputFormat();

    J2K_CodecType codecType = (xfer_ == EXS_JPEG2000LosslessOnly || xfer_ == EXS_HighThroughputJPEG2000LosslessOnly
                                  || xfer_ == EXS_HighThroughputJPEG2000withRPCLOptionsLosslessOnly)
        ? EJ2CT_jpeg2000
        : EJ2CT_htj2k;

    // полный размер кадра в свежем виде
    uint64_t frame_raw_size = plane_size * samplesPerPixel;
    // начальный размер буфера для скомпрессированных данных
    uint64_t frame_compressed_initial_buf_size
        = calcInitialCodestreamBufSize(frame_raw_size, depth, samplesPerPixel, losslessProcess);

    // используем дельту 4МБ если не хватит размера буфера
    OFMemoryBufferOutputStream stream(frame_compressed_initial_buf_size, 4 * 1024 * 1024);

    result = somi::jp2kEncodeBuffer(width,
        height,
        bytesPerSample * 8,
        depth,
        isSigned,
        colorModel,
        planes,
        planeShift,
        codecType,
        progressionOrder,
        losslessProcess,
        compressionRatio,
        fmt,
        stream);

    if (result.bad())
        return result;

    compressedSize = stream.size();
    result = pixelSequence->storeCompressedFrame(
        offsetList, reinterpret_cast<Uint8*>(const_cast<char*>(stream.data())), stream.size(), fragmentSize);

    return result;
}
