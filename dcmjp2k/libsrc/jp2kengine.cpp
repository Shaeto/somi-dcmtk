#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofconsol.h"
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmimgle/diutils.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h"  /* for class DicomImage */

#include <math.h>

#include "jp2kengine.h"

OFCondition jp2kEncodeBuffer(
    unsigned long columns,
    unsigned long rows,
    Uint16 samplesPerPixel,
    Uint16 bitsPerSample,
    OFBool signedSample,
    Uint16 imagePlanarConfiguration,
    jp2kEncodeBufferFmt fmt,
    const void **planes,
    Uint8*& to,
    STD_NAMESPACE ostream *toStream,
    Uint32& length,
    OFBool losslessProcess,
    double compressionRatio)
{
    return EC_NotYetImplemented;
}

OFCondition jp2kDecodeBuffer(
    Uint8 *compressedFrameBuffer,
    Uint32 compressedFrameBufferSize,
    Uint8 *uncompressedFrameBuffer,
    Uint32 uncompressedFrameBufferSize,
    OFString& decompressedColorModel)
{
    if (compressedFrameBuffer==NULL || uncompressedFrameBuffer==NULL) return EC_IllegalCall;

    return EC_NotYetImplemented;
}
