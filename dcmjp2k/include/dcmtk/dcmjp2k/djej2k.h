#ifndef DJEJ2K_H
#define DJEJ2K_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/oflist.h"
#include "dcmtk/dcmjp2k/djencabs.h"

class DJ2KCodecParameter;

/** this class encapsulates the compression routines of the
 *  IJG JPEG library configured for 8 bits/sample. 
 */
class DJCompressJ2K: public DJ2KEncoder
{
public:

  /** constructor for lossy JPEG
   *  @param cp codec parameters
   *  @param mode mode of operation
   *  @param quality compression quality
   */
  DJCompressJ2K(const DJ2KCodecParameter& cp, EJ_Mode mode, Uint8 quality, Uint8 bitsPerSample);

  /** constructor for lossless JPEG
   *  @param cp codec parameters
   *  @param prediction predictor
   *  @param ptrans point transform
   */
  DJCompressJ2K(const DJ2KCodecParameter& cp, EJ_Mode mode, int prediction, int ptrans, Uint8 bitsPerSample);

  /// destructor
  virtual ~DJCompressJ2K();

  /** single frame compression routine for 8..16-bit raw pixel data.
   *  @param columns columns of frame
   *  @param rows rows of frame
   *  @param interpr photometric interpretation of input frame
   *  @param samplesPerPixel samples per pixel of input frame
   *  @param image_buffer pointer to frame buffer
   *  @param to compressed frame returned in this parameter upon success
   *  @param length length of compressed frame (in bytes) returned in this parameter
   *    upon success; length guaranteed to be always even.
   *  @return EC_Normal if successful, an error code otherwise.
   */
  virtual OFCondition encode(
    Uint16 columns,
    Uint16 rows,
    EP_Interpretation interpr,
    Uint16 samplesPerPixel,
    Uint16 bitsPerSample,
    OFBool signedSample,
    OFBool jp2Fmt,
    Uint16 *image_buffer,
    Uint8 *&to,
    FILE *toFile,
    Uint32 &length);

  /** returns the number of bytes per sample that will be expected when encoding.
   */
  virtual Uint16 bytesPerSample() const;

  /** returns the number of bits per sample that will be expected when encoding.
   */
  virtual Uint16 bitsPerSample() const;

  virtual void outputMessage(void *arg) const;

private:

  /// private undefined copy constructor
  DJCompressJ2K(const DJCompressJ2K&);

  /// private undefined copy assignment operator
  DJCompressJ2K& operator=(const DJCompressJ2K&);

  /// cleans up pixelDataList, called from destructor and error handlers
  void cleanup();

  /// codec parameters
  const DJ2KCodecParameter *cparam;
  
  /// for lossy compression, defines compression quality factor
  Uint8 quality;

  /// for lossless compression, defines selection value
  int psv;

  /// for lossless compression, defines point transform
  int pt;

  /// enum for mode of operation (baseline, sequential, progressive etc.)
  EJ_Mode modeofOperation;

  int m_bitsPerSample;
};

#endif