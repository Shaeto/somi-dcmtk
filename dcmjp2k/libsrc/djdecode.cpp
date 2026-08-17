#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djdecode.h"
#include "dcmtk/dcmdata/dccodec.h"  /* for DcmCodecStruct */
#include "dcmtk/dcmjp2k/djcparam.h"
#include "dcmtk/dcmjp2k/djcodecd.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

// initialization of static members
OFBool DJ2KDecoderRegistration::registered_                            = OFFalse;
DJ2KCodecParameter *DJ2KDecoderRegistration::cp_                       = NULL;
DJ2KLosslessDecoder *DJ2KDecoderRegistration::losslessdecoder_         = NULL;
DJ2KNearLosslessDecoder *DJ2KDecoderRegistration::nearlosslessdecoder_ = NULL;
DJPXLosslessDecoder *DJ2KDecoderRegistration::jpx_losslessdecoder_     = NULL;
DJPXNearLosslessDecoder *DJ2KDecoderRegistration::jpx_nearlosslessdecoder_ = NULL;
#ifdef ENABLE_HTJ2K
DHTJ2KDecoder *DJ2KDecoderRegistration::htj2k_decoder_                 = NULL;
DHTJ2KLosslessCompressionDecoder *DJ2KDecoderRegistration::htj2k_losslessdecoder_ = NULL;
DHTJ2KLosslessOnlyDecoder *DJ2KDecoderRegistration::htj2k_losslessonlydecoder_ = NULL;
#endif

void DJ2KDecoderRegistration::registerCodecs(
    J2K_UIDCreation uidcreation,
    J2K_PlanarConfiguration planarconfig,
    OFBool ignoreOffsetTable)
{
  DCMJ2KInitLogMessaging();

  if (! registered_)
  {
    cp_ = new DJ2KCodecParameter(uidcreation, planarconfig, ignoreOffsetTable);
    if (cp_)
    {
      losslessdecoder_ = new DJ2KLosslessDecoder();
      if (losslessdecoder_) DcmCodecList::registerCodec(losslessdecoder_, NULL, cp_);

      nearlosslessdecoder_ = new DJ2KNearLosslessDecoder();
      if (nearlosslessdecoder_) DcmCodecList::registerCodec(nearlosslessdecoder_, NULL, cp_);

      jpx_losslessdecoder_ = new DJPXLosslessDecoder();
      if (jpx_losslessdecoder_) DcmCodecList::registerCodec(jpx_losslessdecoder_, NULL, cp_);

      jpx_nearlosslessdecoder_ = new DJPXNearLosslessDecoder();
      if (jpx_nearlosslessdecoder_) DcmCodecList::registerCodec(jpx_nearlosslessdecoder_, NULL, cp_);

#ifdef ENABLE_HTJ2K
      htj2k_decoder_ = new DHTJ2KDecoder();
      if (htj2k_decoder_) DcmCodecList::registerCodec(htj2k_decoder_, NULL, cp_);

      htj2k_losslessdecoder_ = new DHTJ2KLosslessCompressionDecoder();
      if (htj2k_losslessdecoder_) DcmCodecList::registerCodec(htj2k_losslessdecoder_, NULL, cp_);

      htj2k_losslessonlydecoder_ = new DHTJ2KLosslessOnlyDecoder();
      if (htj2k_losslessonlydecoder_) DcmCodecList::registerCodec(htj2k_losslessonlydecoder_, NULL, cp_);
#endif
      registered_ = OFTrue;
    }
  }
}

void DJ2KDecoderRegistration::cleanup()
{
  if (registered_)
  {
    DcmCodecList::deregisterCodec(losslessdecoder_);
    DcmCodecList::deregisterCodec(nearlosslessdecoder_);
    DcmCodecList::deregisterCodec(jpx_losslessdecoder_);
    DcmCodecList::deregisterCodec(jpx_nearlosslessdecoder_);
#ifdef ENABLE_HTJ2K
    DcmCodecList::deregisterCodec(htj2k_decoder_);
    DcmCodecList::deregisterCodec(htj2k_losslessdecoder_);
    DcmCodecList::deregisterCodec(htj2k_losslessonlydecoder_);
#endif

    delete losslessdecoder_;
    delete nearlosslessdecoder_;
    delete jpx_losslessdecoder_;
    delete jpx_nearlosslessdecoder_;
#ifdef ENABLE_HTJ2K
    delete htj2k_decoder_;
    delete htj2k_losslessdecoder_;
    delete htj2k_losslessonlydecoder_;
#endif
    delete cp_;
    registered_ = OFFalse;
#ifdef DEBUG
    // not needed but useful for debugging purposes
    losslessdecoder_ = NULL;
    nearlosslessdecoder_ = NULL;
    jpx_losslessdecoder_ = NULL;
    jpx_nearlosslessdecoder_ = NULL;
#ifdef ENABLE_HTJ2K
    htj2k_decoder_ = NULL;
    htj2k_losslessdecoder_ = NULL;
    htj2k_losslessonlydecoder_ = NULL;
#endif
    cp_      = NULL;
#endif
  }
}
