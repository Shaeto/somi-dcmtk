#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofconsol.h"
#include "dcmtk/dcmdata/dctypes.h"
#include "dcmtk/dcmimgle/diimage.h"
#include "dcmtk/dcmjp2k/dipjp2.h"

#include "dcmtk/dcmjp2k/djcparam.h"
#include "jp2kengine.h"

#include <grok.h>

/*----------------*
 *  constructors  *
 *----------------*/

DiJPEG2000Plugin::DiJPEG2000Plugin()
    : DiPluginFormat()
{
    Format = EJ2O_format_jpc;
    lossyMode = OFFalse;
    trueLosslessMode = OFFalse;
    force8BitMode = OFFalse;
    compressionRatio = 0.2;
    compressedSize = 0;
    tileSizeX = 0;
    tileSizeY = 0;
    numLevels = 6;
    progressionOrder = EJ2O_progression_lrcp;
}


DiJPEG2000Plugin::~DiJPEG2000Plugin()
{
}


/*------------------*
 *  implementation  *
 *------------------*/

void DiJPEG2000Plugin::setOutputFormat(J2K_OutputFormat format)
{
    Format = format;
}

void DiJPEG2000Plugin::setLossyMode(OFBool lossy_mode)
{
    lossyMode = lossy_mode;
}

void DiJPEG2000Plugin::setTrueLosslessMode(OFBool true_lossless_mode)
{
    trueLosslessMode = true_lossless_mode;
}

void DiJPEG2000Plugin::setForce8BitMode(OFBool force_8b_mode)
{
    force8BitMode = force_8b_mode;
}

void DiJPEG2000Plugin::setCompressionRatio(double ratio)
{
    if (ratio > 0.0 && ratio < 1.0)
        compressionRatio = ratio;
}

void DiJPEG2000Plugin::setCompressedSize(unsigned int size)
{
    compressedSize = size;
}

void DiJPEG2000Plugin::setTileSizeX(unsigned int size_x)
{
    tileSizeX = size_x;
}

void DiJPEG2000Plugin::setTileSizeY(unsigned int size_y)
{
    tileSizeY = size_y;
}

void DiJPEG2000Plugin::setLevels(unsigned int levels)
{
    numLevels = levels;
}

void DiJPEG2000Plugin::setProgressionOrder(J2K_Progression order)
{
    progressionOrder = order;
}

int DiJPEG2000Plugin::write(DiImage *image,
                            STD_NAMESPACE ostream& stream,
                            const unsigned long frame) const
{
    int result = 0;
    if ((image != NULL) && stream.good())
    {
        /* create bitmap with 8 bits per sample */
        const void *data = image->getOutputData(frame, 8 /*bits*/, 0 /*planar*/);
        if (data != NULL)
        {
            const OFBool isMono = (image->getInternalColorModel() == EPI_Monochrome1) ||
                                  (image->getInternalColorModel() == EPI_Monochrome2);

            /* taking the address of the variable prevents register allocation
             * which is needed here because otherwise longjmp might clobber
             * the content of the variable
             */
            if (isMono)
            {
                /* nothing */
            };

            const void *planes[3] = {data, ((Uint8 *)data + 1), ((Uint8 *)data + 1)};

            Uint32 jpegLen  = 0;
            Uint8 *jpegData = NULL;

            jp2kEncodeBufferFmt fmt = jp2kEncodeBufferFmt::jp2;
            switch(Format)
            {
                case EJ2O_format_jpc:
                    fmt = jp2kEncodeBufferFmt::jpc;
                    break;
                case EJ2O_format_jp2:
                    fmt = jp2kEncodeBufferFmt::jp2;
                    break;
                case EJ2O_format_jpx:
                    fmt = jp2kEncodeBufferFmt::jpx;
                    break;
                case EJ2O_format_htj2k:
                    fmt = jp2kEncodeBufferFmt::htj2k;
                    break;
            }
            if (jp2kEncodeBuffer(image->getColumns(), image->getRows(),
                                 isMono ? 1 : 3, 8 /*image->getBits()*/,
                                 OFFalse, 0,
                                 fmt,
                                 planes, jpegData, &stream, jpegLen, (trueLosslessMode || !lossyMode), compressionRatio).good())
            {
                /* All done. */
                result = 1;
            }
        }
        /* delete pixel data */
        image->deleteOutputData();
    }
    return result;
}

OFString DiJPEG2000Plugin::getLibraryVersionString()
{
    /* create version information */
    return (OFString) "JPEG-2000 Grok version " + grk_version();
}
