#ifndef D2KDEFINE_H
#define D2KDEFINE_H

#include "dcmtk/config/osconfig.h"

#include "dcmtk/ofstd/ofdefine.h"

#ifdef dcmjp2k_EXPORTS
#define DCMTK_DCMJP2K_EXPORT DCMTK_DECL_EXPORT
#else
#define DCMTK_DCMJP2K_EXPORT DCMTK_DECL_IMPORT
#endif

#endif