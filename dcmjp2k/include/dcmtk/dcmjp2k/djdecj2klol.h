#ifndef DJDECJ2KLOL_H
#define DJDECJ2KLOL_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djcodecd.h" /* for class DJ2KCodecDecoder */

/** Decoder class for JPEG-2000 Lossless
 */
class DJDecoderJ2KLossless : public DJ2KCodecDecoder
{
public: 

  /// default constructor
  DJDecoderJ2KLossless();

  /// destructor
  virtual ~DJDecoderJ2KLossless();

  /** returns the transfer syntax that this particular codec
   *  is able to encode and decode.
   *  @return supported transfer syntax
   */
  virtual E_TransferSyntax supportedTransferSyntax() const;

private:

  /** creates an instance of the compression library to be used for decoding.
   *  @param toRepParam representation parameter passed to decode()
   *  @param cp codec parameter passed to decode()
   *  @param bitsPerSample bits per sample for the image data
   *  @param isYBR flag indicating whether DICOM photometric interpretation is YCbCr
   *  @return pointer to newly allocated decoder object
   */
  virtual DJ2KDecoder *createDecoderInstance(
    const DcmRepresentationParameter * toRepParam,
    const DJ2KCodecParameter *cp,
    Uint8 bitsPerSample,
    OFBool isYBR) const;

};

#endif