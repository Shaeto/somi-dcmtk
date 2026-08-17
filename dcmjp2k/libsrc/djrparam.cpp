#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmjp2k/djrparam.h"
#include "dcmtk/ofstd/ofstd.h"

DJ2KRepresentationParameter::DJ2KRepresentationParameter(
    double compressRate,
    OFBool losslessProcess)
: DcmRepresentationParameter()
, compressionRatio_(compressRate)
, losslessProcess_(losslessProcess)
{
}

DJ2KRepresentationParameter::DJ2KRepresentationParameter(const DJ2KRepresentationParameter& arg)
: DcmRepresentationParameter(arg)
, compressionRatio_(arg.compressionRatio_)
, losslessProcess_(arg.losslessProcess_)
{
}

DJ2KRepresentationParameter::~DJ2KRepresentationParameter()
{
}  

DcmRepresentationParameter *DJ2KRepresentationParameter::clone() const
{
  return new DJ2KRepresentationParameter(*this);
}

const char *DJ2KRepresentationParameter::className() const
{
  return "DJ2KRepresentationParameter";
}

OFBool DJ2KRepresentationParameter::operator==(const DcmRepresentationParameter &arg) const
{
  const char *argname = arg.className();
  if (argname)
  {
    OFString argstring(argname);
    if (argstring == className())
    {
      const DJ2KRepresentationParameter& argll = OFreinterpret_cast(const DJ2KRepresentationParameter &, arg);
      if (losslessProcess_ && argll.losslessProcess_) return OFTrue;
      else if (losslessProcess_ != argll.losslessProcess_) return OFFalse;
	  else if (compressionRatio_ != argll.compressionRatio_) return OFFalse;
      return OFTrue;
    }	
  }
  return OFFalse;
}
