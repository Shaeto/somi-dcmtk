#ifndef DCMJP2K_DJRPARAM_H
#define DCMJP2K_DJRPARAM_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dcpixel.h" /* for class DcmRepresentationParameter */
#include "dcmtk/dcmjp2k/d2kdefine.h"

/** representation parameter for JPEG-2000
 */
class DCMTK_DCMJP2K_EXPORT DJ2KRepresentationParameter: public DcmRepresentationParameter
{
public:

  /** constructor
   *  @param nearlosslessDeviation used as parameter NEAR in JPEG-LS nearlossless-encoding process
   *  @param losslessProcess true if lossless process is requested
   */
  DJ2KRepresentationParameter(
    double compressionRatio,
    OFBool losslessProcess);

  /// copy constructor
  DJ2KRepresentationParameter(const DJ2KRepresentationParameter& arg);

  /// destructor
  virtual ~DJ2KRepresentationParameter();

  /** this methods creates a copy of type DcmRepresentationParameter *
   *  it must be overweritten in every subclass.
   *  @return copy of this object
   */
  virtual DcmRepresentationParameter *clone() const;

  /** returns the class name as string.
   *  can be used in operator== as poor man's RTTI replacement.
   */
  virtual const char *className() const;

  /** compares an object to another DcmRepresentationParameter.
   *  Implementation must make sure that classes are comparable.
   *  @param arg representation parameter to compare with
   *  @return true if equal, false otherwise.
   */
  virtual OFBool operator==(const DcmRepresentationParameter &arg) const;

  /** returns the desired NEAR parameter
   *  @return return desired NEAR-Parameter
   */
  double getcompressionRatio() const
  {
    return compressionRatio_;
  }

  /** returns true if lossless compression is desired
   *  @return true if lossless compression is desired
   */
  OFBool useLosslessProcess() const
  {
    return losslessProcess_;
  }

private:

  /** desired quality parameter
   *  Default is 0 (lossless compression).
   *  Ignored during lossless compression.
   */
  double compressionRatio_;

  /// true if lossless process should be used even in lossy transfer syntax
  OFBool losslessProcess_;

};

#endif