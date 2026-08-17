#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djencode.h"
#include "dcmtk/dcmdata/dccodec.h"  /* for DcmCodecStruct */
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/dcmjp2k/djcodece.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

// initialization of static members
OFBool DJ2KEncoderRegistration::registered_                             = OFFalse;
DJ2KCodecParameter *DJ2KEncoderRegistration::cp_                        = NULL;
DJ2KLosslessEncoder *DJ2KEncoderRegistration::jp2_losslessencoder_          = NULL;
DJ2KNearLosslessEncoder *DJ2KEncoderRegistration::jp2_nearlosslessencoder_  = NULL;
DJPXLosslessEncoder *DJ2KEncoderRegistration::jpx_losslessencoder_          = NULL;
DJPXNearLosslessEncoder *DJ2KEncoderRegistration::jpx_nearlosslessencoder_  = NULL;
#ifdef ENABLE_HTJ2K
DHTJ2KEncoder *DJ2KEncoderRegistration::htj2k_encoder_                      = NULL;
DHTJ2KLosslessOnlyEncoder *DJ2KEncoderRegistration::htj2k_losslessonlyencoder_ = NULL;
DHTJ2KLosslessCompressionEncoder *DJ2KEncoderRegistration::htj2k_nearlosslessencoder_ = NULL;
#endif

void DJ2KEncoderRegistration::registerCodecs(
    OFBool preferCookedEncoding,
    Uint32 fragmentSize,
    OFBool createOffsetTable,
    J2K_UIDCreation uidCreation,
    OFBool convertToSC,
    J2K_Progression progressionMode)
{
  DCMJ2KInitLogMessaging();

  if (! registered_)
  {
    cp_ = new DJ2KCodecParameter(preferCookedEncoding, fragmentSize, createOffsetTable, uidCreation,
      convertToSC, EJ2KPC_restore, OFFalse, progressionMode);

    if (cp_)
    {
      jp2_losslessencoder_ = new DJ2KLosslessEncoder();
      if (jp2_losslessencoder_) DcmCodecList::registerCodec(jp2_losslessencoder_, NULL, cp_);
      jp2_nearlosslessencoder_ = new DJ2KNearLosslessEncoder();
      if (jp2_nearlosslessencoder_) DcmCodecList::registerCodec(jp2_nearlosslessencoder_, NULL, cp_);
      jpx_losslessencoder_ = new DJPXLosslessEncoder();
      if (jpx_losslessencoder_) DcmCodecList::registerCodec(jpx_losslessencoder_, NULL, cp_);
      jpx_nearlosslessencoder_ = new DJPXNearLosslessEncoder();
      if (jpx_nearlosslessencoder_) DcmCodecList::registerCodec(jpx_nearlosslessencoder_, NULL, cp_);
#ifdef ENABLE_HTJ2K
      htj2k_encoder_ = new DHTJ2KEncoder();
      if (htj2k_encoder_) DcmCodecList::registerCodec(htj2k_encoder_, NULL, cp_);
      htj2k_losslessonlyencoder_ = new DHTJ2KLosslessOnlyEncoder();
      if (htj2k_losslessonlyencoder_) DcmCodecList::registerCodec(htj2k_losslessonlyencoder_, NULL, cp_);
      htj2k_nearlosslessencoder_ = new DHTJ2KLosslessCompressionEncoder();
      if (htj2k_nearlosslessencoder_) DcmCodecList::registerCodec(htj2k_nearlosslessencoder_, NULL, cp_);
#endif
      registered_ = OFTrue;
    }
  }
}

void DJ2KEncoderRegistration::cleanup()
{
  if (registered_)
  {
    DcmCodecList::deregisterCodec(jp2_losslessencoder_);
    DcmCodecList::deregisterCodec(jp2_nearlosslessencoder_);
    DcmCodecList::deregisterCodec(jpx_losslessencoder_);
    DcmCodecList::deregisterCodec(jpx_nearlosslessencoder_);
#ifdef ENABLE_HTJ2K
    DcmCodecList::deregisterCodec(htj2k_encoder_);
    DcmCodecList::deregisterCodec(htj2k_losslessonlyencoder_);
    DcmCodecList::deregisterCodec(htj2k_nearlosslessencoder_);
#endif
    delete jp2_losslessencoder_;
    delete jp2_nearlosslessencoder_;
    delete jpx_losslessencoder_;
    delete jpx_nearlosslessencoder_;
#ifdef ENABLE_HTJ2K
    delete htj2k_encoder_;
    delete htj2k_losslessonlyencoder_;
    delete htj2k_nearlosslessencoder_;
#endif
    delete cp_;
    registered_ = OFFalse;
#ifdef DEBUG
    // not needed but useful for debugging purposes
    jp2_losslessencoder_ = NULL;
    jp2_nearlosslessencoder_ = NULL;
    jpx_losslessencoder_ = NULL;
    jpx_nearlosslessencoder_ = NULL;
#ifdef ENABLE_HTJ2K
    htj2k_encoder_ = NULL;
    htj2k_losslessonlyencoder_ = NULL;
    htj2k_nearlosslessencoder_ = NULL;
#endif
    cp_     = NULL;
#endif
  }
}
