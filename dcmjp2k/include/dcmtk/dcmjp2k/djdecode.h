#ifndef DCMJP2K_DJDECODE_H
#define DCMJP2K_DJDECODE_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oftypes.h"      /* for OFBool */
#include "dcmtk/dcmjp2k/dj2kutil.h"  /* for enums */
#include "dcmtk/dcmjp2k/d2kdefine.h"

class DJ2KCodecParameter;
class DJ2KLosslessDecoder;
class DJ2KNearLosslessDecoder;
class DJPXLosslessDecoder;
class DJPXNearLosslessDecoder;
class DHTJ2KDecoder;
class DHTJ2KLosslessCompressionDecoder;
class DHTJ2KLosslessOnlyDecoder;

/** singleton class that registers decoders for all supported JPEG-LS processes.
 */
class DCMTK_DCMJP2K_EXPORT DJ2KDecoderRegistration
{
public:

  /** registers decoder for all supported JPEG-LS processes.
   *  If already registered, call is ignored unless cleanup() has
   *  been performed before.
   *  @param uidcreation flag indicating whether or not
   *    a new SOP Instance UID should be assigned upon decompression.
   *  @param planarconfig flag indicating how planar configuration
   *    of color images should be encoded upon decompression.
   *  @param ignoreOffsetTable flag indicating whether to ignore the offset table when decompressing multiframe images
   */
  static void registerCodecs(
    J2K_UIDCreation uidcreation = EJ2KUC_default,
    J2K_PlanarConfiguration planarconfig = EJ2KPC_restore,
    OFBool ignoreOffsetTable = OFFalse);

  /** deregisters decoders.
   *  Attention: Must not be called while other threads might still use
   *  the registered codecs, e.g. because they are currently decoding
   *  DICOM data sets through dcmdata.
   */
  static void cleanup();

private:

  /// flag indicating whether the decoders are already registered.
  static OFBool registered_;

  /// pointer to codec parameter shared by all decoders
  static DJ2KCodecParameter *cp_;

  /// pointer to lossless decoder
  static DJ2KLosslessDecoder *losslessdecoder_;

  /// pointer to near-lossless decoder
  static DJ2KNearLosslessDecoder *nearlosslessdecoder_;

  /// pointer to decoder for lossless JPEG-2000 Multicomponent
  static DJPXLosslessDecoder *jpx_losslessdecoder_;

  /// pointer to decoder for lossy JPEG-2000 Multicomponent
  static DJPXNearLosslessDecoder *jpx_nearlosslessdecoder_;

  static DHTJ2KDecoder *htj2k_decoder_;

  static DHTJ2KLosslessCompressionDecoder *htj2k_losslessdecoder_;

  static DHTJ2KLosslessOnlyDecoder *htj2k_losslessonlydecoder_;

};

#endif