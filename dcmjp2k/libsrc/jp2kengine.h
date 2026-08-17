#ifndef _JP2KENGINE_H
#define _JP2KENGINE_H

#include "dcmtk/ofstd/ofstdinc.h"
#include "dcmtk/ofstd/oftypes.h"
#include "dcmtk/ofstd/ofcond.h"

enum class jp2kEncodeBufferFmt
{
    jpc,
    jp2,
    jpx,
    htj2k
};

OFCondition jp2kEncodeBuffer(
    unsigned long columns,
    unsigned long rows,
    Uint16 samplesPerPixel,
    Uint16 bitsPerSample,
    OFBool signedSample,
    Uint16 planarConfig,
    jp2kEncodeBufferFmt fmt,
    const void **planes,
    Uint8*& to,
    STD_NAMESPACE ostream *toStream,
    Uint32& length,
/*
    OFTrue - reversible (lossless) wavelet transformation, no quantization or code stream truncation
    OFFalse - irreversible wavelet transformation with code stream truncation
*/
    OFBool losslessProcess,
/*
   This option specifies the compression ratio for lossy compression.
   The default ratio of 0.2 means that the image will be compressed
   to 20% of the original size. The original size is caculated based
   on Bits Stored, not Bits Allocated (i.e. may be smaller than the
   size of the raw Pixel Data element)
*/
    double compressionRatio);

OFCondition jp2kDecodeBuffer(
    Uint8 *compressedFrameBuffer,
    Uint32 compressedFrameBufferSize,
    Uint8 *uncompressedFrameBuffer,
    Uint32 uncompressedFrameBufferSize,
    OFString& decompressedColorModel);

#endif // _JP2KENGINE_H