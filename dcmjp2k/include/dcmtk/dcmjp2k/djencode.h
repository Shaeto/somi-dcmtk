#ifndef DCMJP2K_DJENCODE_H
#define DCMJP2K_DJENCODE_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oftypes.h"  /* for OFBool */
#include "dcmtk/dcmjp2k/dj2kutil.h"
#include "dcmtk/dcmdata/dctypes.h"  /* for Uint32 */
#include "dcmtk/dcmjp2k/djcparam.h" /* for class DJ2KCodecParameter */
#include "dcmtk/dcmjp2k/d2kdefine.h"

class DJ2KCodecParameter;
class DJ2KLosslessEncoder;
class DJ2KNearLosslessEncoder;
class DJPXLosslessEncoder;
class DJPXNearLosslessEncoder;
class DHTJ2KEncoder;
class DHTJ2KLosslessCompressionEncoder;
class DHTJ2KLosslessOnlyEncoder;

/** singleton class that registers encoders for all supported JPEG-LS processes.
 */
class DCMTK_DCMJP2K_EXPORT DJ2KEncoderRegistration
{
public:

  /** registers encoders for all supported JPEG-LS processes.
   *  If already registered, call is ignored unless cleanup() has
   *  been performed before.
   *  @param preferCookedEncoding      true if the "cooked" lossless encoder should be preferred over the "raw" one
   *  @param fragmentSize              maximum fragment size (in kbytes) for compression, 0 for unlimited.
   *  @param createOffsetTable         create offset table during image compression
   *  @param uidCreation               mode for SOP Instance UID creation
   *  @param convertToSC               flag indicating whether image should be converted to Secondary Capture upon compression
   *  @param jplsInterleaveMode        flag describing which interleave the JPEG-LS datastream should use
   */
  static void registerCodecs(
    OFBool preferCookedEncoding = OFTrue,
    Uint32 fragmentSize = 0,
    OFBool createOffsetTable = OFTrue,
    J2K_UIDCreation uidCreation = EJ2KUC_default,
    OFBool convertToSC = OFFalse,
    J2K_Progression progressionMode = EJ2O_progression_lrcp);

  /** deregisters encoders.
   *  Attention: Must not be called while other threads might still use
   *  the registered codecs, e.g. because they are currently encoding
   *  DICOM data sets through dcmdata.
   */
  static void cleanup();

private:

  /// flag indicating whether the encoders are already registered.
  static OFBool registered_;

  /// pointer to codec parameter shared by all encoders
  static DJ2KCodecParameter *cp_;

  /// pointer to encoder for lossless JPEG-2000
  static DJ2KLosslessEncoder  *jp2_losslessencoder_;

  /// pointer to encoder for lossy JPEG-2000
  static DJ2KNearLosslessEncoder *jp2_nearlosslessencoder_;

  /// pointer to encoder for lossless JPEG-2000 Multicomponent
  static DJPXLosslessEncoder  *jpx_losslessencoder_;

  /// pointer to encoder for lossy JPEG-2000 Multicomponent
  static DJPXNearLosslessEncoder *jpx_nearlosslessencoder_;

  static DHTJ2KEncoder *htj2k_encoder_;

  static DHTJ2KLosslessOnlyEncoder *htj2k_losslessonlyencoder_;

  static DHTJ2KLosslessCompressionEncoder *htj2k_nearlosslessencoder_;

};

#endif