/*
 *
 *  Copyright (C) 2016-2025, OFFIS e.V.
 *  All rights reserved.  See COPYRIGHT file for details.
 *
 *  This software and supporting documentation were developed by
 *
 *    OFFIS e.V.
 *    R&D Division Health
 *    Escherweg 2
 *    D-26121 Oldenburg, Germany
 *
 *  Module:  dcmdata
 *
 *  Author:  Sebastian Grallert
 *
 *  Purpose: Providing basic JSON formatting functionalities
 *
 */


#include "dcmtk/config/osconfig.h"    /* make sure OS specific configuration is included first */

#include "dcmtk/dcmdata/dcjson.h"
#include "dcmtk/ofstd/ofdefine.h"
#include "dcmtk/ofstd/ofstring.h"
#include "dcmtk/ofstd/offile.h"
#include "dcmtk/ofstd/ofsha256.h"
#include "dcmtk/ofstd/ofstream.h"
#include "dcmtk/dcmdata/dctypes.h"
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmdata/dcpxitem.h"
#include "dcmtk/dcmdata/dcpixseq.h"

#include <cassert>

void DcmJsonFormat::escapeControlCharacters(STD_NAMESPACE ostream &out, const OFString &value)
{
    // escapes all forbidden control characters in JSON
    for (size_t i = 0; i < value.size(); ++i)
    {
        const char c = value.at(i);
        switch (c)
        {
        case '\\':
            out << "\\\\";
            break;
        case '"':
            out << "\\\"";
            break;
        case '\b':
            out << "\\b";
            break;
        case '\n':
            out << "\\n";
            break;
        case '\r':
            out << "\\r";
            break;
        case '\t':
            out << "\\t";
            break;
        case '\f':
            out << "\\f";
            break;
        default:
            // escapes all other control characters
            if (c >= '\0' && c < ' ')
            {
                out << "\\u" << STD_NAMESPACE hex
                    << STD_NAMESPACE setw(4) << STD_NAMESPACE setfill('0')
                    << OFstatic_cast(unsigned, OFstatic_cast(unsigned char, c));
            }
            else
            {
                out << c;
            }
        }
    }
}

// Formats the number to JSON standard as DecimalString
void DcmJsonFormat::normalizeDecimalString(OFString &value)
{
    // remove all plus characters that may occur in the string.
    // These are permitted in DICOM but not in JSON.
    size_t pos;
    while (OFString_npos != (pos = value.find('+')))
        value.erase(pos,1);

    // check if the first character is a minus sign.
    // if so, remove it and set "minus" to true
    OFBool minus = OFFalse;

    if (value.length() > 0 && value[0] == '-')
    {
        value = value.substr(1);
        minus = OFTrue;
    }

    if (value.length() >= 3)
    {
        /// convert 'nan' and 'inf' produced by OFstandard::ftoa to Javascript JSON 'NaN' and 'Infinity'
        switch (value[0])
        {
        case 'n': // may be 'nan'
            if (value[1] == 'a' && value[2] == 'n')
            {
                value = "NaN";
                return;
            }
            break;
        case 'i': // may be 'inf'
            if (value[1] == 'n' && value[2] == 'f')
            {
                if (minus)
                    value = "-Infinity";
                else value = "Infinity";
                return;
            }
            break;
        default:
            break;
        }
    }
    // remove leading zeroes from the significand
    pos = value.find_first_not_of("0");

    if (pos == OFString_npos)
        value = "0";
    else
    {
        // make sure that the significand does not start
        // with a period, in this case, prepend a zero
        if (value[pos] == '.')
            value = '0' + value.substr(pos);
        else
            value = value.substr(pos);
    }

    // add back any minus sign
    if (minus)
        value = '-' + value;

    // make sure that the significand does not end
    // with a period
    if (OFString_npos != (pos = value.find('.')))
    {
        if (pos == value.length() -1)
        {
            // number ends with a period. Add a zero
            value.append("0");
        }
        else if ((value[pos+1] < '0') || (value[pos+1] > '9'))
        {
            // no digit after period. Insert a zero
            value.insert(pos+1, "0");
        }
    }
}

// Formats the number to JSON standard as IntegerString
void DcmJsonFormat::normalizeIntegerString(OFString &value)
{
    // remove all plus characters that may occur in the string.
    // These are permitted in DICOM but not in JSON.
    size_t pos;
    while (OFString_npos != (pos = value.find('+')))
        value.erase(pos,1);

    OFBool minus = OFFalse;

    if (value.length() > 0 && value[0] == '-')
    {
        value = value.substr(1);
        minus = OFTrue;
    }

    pos = value.find_first_not_of("0");

    if (pos == OFString_npos)
        value = "0";
    else
        value = value.substr(pos);

    if (minus)
        value = '-' + value;
}

// Print a string in JSON format
void DcmJsonFormat::printString(STD_NAMESPACE ostream &out,
                                const OFString &value)
{
    out << "\"";
    escapeControlCharacters(out, value);
    out << "\"";
}

// Print a string in JSON format
// Print null if OFString is empty
void DcmJsonFormat::printValueString(STD_NAMESPACE ostream &out,
                                     const OFString &value)
{
    if (!value.empty())
    {
        printString(out, value);
    }
    else
    {
        out << "null";
    }
}

// Print a integer in JSON format
// Print null if OFString is empty
void DcmJsonFormat::printNumberInteger(STD_NAMESPACE ostream &out,
                                       OFString &value)
{
    if (!value.empty())
    {
        normalizeIntegerString(value);
        out << value;
    }
    else
    {
        out << "null";
    }
}

// Print a decimal in JSON format
// Print null if OFString is empty
void DcmJsonFormat::printNumberDecimal(STD_NAMESPACE ostream &out,
                                       OFString &value)
{
    if (!value.empty())
    {
        normalizeDecimalString(value);
        out << value;
    }
    else
    {
        out << "null";
    }
}

// Print the prefix for Value
void DcmJsonFormat::printValuePrefix(STD_NAMESPACE ostream &out)
{
    out << "," << newline() << indent() << "\"Value\":" << space() << "[" << newline();
    out << ++indent();
}

// Print the suffix for Value
void DcmJsonFormat::printValueSuffix(STD_NAMESPACE ostream &out)
{
    out << newline() << --indent() << "]";
}

// Print the prefix for BulkDataURI
void DcmJsonFormat::printBulkDataURIPrefix(STD_NAMESPACE ostream &out)
{
    out << "," << newline() << indent() << "\"BulkDataURI\":" << space();
}

// Print the prefix for InlineBinary
void DcmJsonFormat::printInlineBinaryPrefix(STD_NAMESPACE ostream &out)
{
    out << "," << newline() << indent() << "\"InlineBinary\":" << space();
}

// Print the prefix for array elements in JSON format
void DcmJsonFormat::printNextArrayElementPrefix(STD_NAMESPACE ostream &out)
{
    out << "," << newline() << indent();
}

OFBool DcmJsonFormat::asBulkDataURI(const DcmTagKey& /*tag*/, Uint32 len) const
{
    // return OFFalse if bulk data is disabled
    if (minBulkDataSize < 0) return OFFalse;

    // return OFFalse if the attribute value is too small
    size_t minSize = (OFstatic_cast(size_t, minBulkDataSize));
    if ((minSize << 10) > len) return OFFalse;

    return OFTrue;
}

void  DcmJsonFormat::getBulkDataDirectory(OFString& directory) const
{
    directory = bulkDataDirectory;
}

void  DcmJsonFormat::getBulkDataURIPrefix(OFString& prefix) const
{
    prefix = bulkDataURIPrefix;
}

void DcmJsonFormat::setMinBulkSize(ssize_t min_bulk_size)
{
    minBulkDataSize = min_bulk_size;
}

void DcmJsonFormat::setBulkURIPrefix(const char *bulk_uri_prefix)
{
    if (bulk_uri_prefix)
    {
        bulkDataURIPrefix = bulk_uri_prefix;
    }
    else bulkDataURIPrefix = "";
}

void DcmJsonFormat::setBulkDir(const char *bulk_dir)
{
    if (bulk_dir)
    {
        bulkDataDirectory = bulk_dir;
    }
    else bulkDataDirectory = ".";

    // if the directory name does not end with a path separator, silently add one
    if ((bulkDataDirectory.length() > 0) && (bulkDataDirectory[bulkDataDirectory.length()-1] != '/') && (bulkDataDirectory[bulkDataDirectory.length()-1] != PATH_SEPARATOR))
    {
        bulkDataDirectory.append(1, PATH_SEPARATOR);
    }
}


OFCondition DcmJsonFormat::writeBulkData(
    STD_NAMESPACE ostream &out,
    DcmElement& elem,
    const char *extension)
{
    DcmTagKey tagkey = elem.getTag();
    Uint32 len = elem.getLength();

    /* for an empty value field, we do not need to do anything */
    if (len > 0)
    {
        OFString bulkDataURI;
        getBulkDataURIPrefix(bulkDataURI);

        if (elem.ident() == EVR_SQ)
        {
            return EC_IllegalCall;
        } else if (elem.ident() == EVR_pixelSQ)
        {
            OFCondition status = EC_Normal;
            DcmPixelSequence *pxlseq = OFstatic_cast(DcmPixelSequence *, &elem);
            unsigned long numItems = pxlseq->card();
            if (numItems < 2)
            {
                DCMDATA_WARN("DcmPixelSequence: pixel sequence is empty");
                return EC_CannotWriteBulkDataFile;
            }

            // compute SHA-2 checksum over all pixel data fragments,
            // not including the basic offset table (i.e. the first item)
            OFSHA256 sha256;
            Uint8 hash[32];
            DcmPixelItem *pixItem = NULL;
            Uint8 *pixelData = NULL;
            Uint32 fragmentLength = 0;
            for (unsigned long i = 1; i < numItems; ++i)
            {
                status = pxlseq->getItem(pixItem, i);
                if (status.bad()) return status;
                fragmentLength = pixItem->getLength();
                status = pixItem->getUint8Array(pixelData);
                if (status.bad()) return status;
                sha256.update(pixelData, fragmentLength);
            }
            sha256.final(hash);

            // determine filename and path
            DcmXfer xfer = pxlseq->getCurrentXfer();
            OFString bulkname;
            char hashstring[3];
            for (int i=0; i < 32; ++i)
            {
                OFStandard::snprintf(hashstring, sizeof(hashstring), "%02x", hash[i]);
                bulkname.append(hashstring);
            }
            bulkname.append(xfer.getFilenameExtension());

            OFString bulkpath;
            getBulkDataDirectory(bulkpath);
            bulkpath.append(bulkname);

            /* check if file already exists. In this case, the file content is the same
             * we would create now since the SHA-256 checksum is the same. So we can just
             * use the existing file.
             */
            if (! OFStandard::fileExists(bulkpath))
            {
                OFFile bulkfile;
                if (! bulkfile.fopen(bulkpath.c_str(), "wb"))
                {
                    DCMDATA_ERROR("Unable to create bulk data file '" << bulkpath << "'");
                    return EC_CannotWriteBulkDataFile;
                }

                // write all fragments into a single file, as specified in DICOM part 18, section 8.7.3.3.2.
                for (unsigned long i = 1; i < numItems; ++i)
                {
                    status = pxlseq->getItem(pixItem, i);
                    if (status.bad()) return status;
                    fragmentLength = pixItem->getLength();
                    status = pixItem->getUint8Array(pixelData);
                    if (status.bad()) return status;
                    if (fragmentLength != bulkfile.fwrite(pixelData, 1, fragmentLength))
                    {
                        DCMDATA_ERROR("Unable to write bulk data to file '" << bulkpath << "'");
                        return EC_CannotWriteBulkDataFile;
                    }
                }

                if (bulkfile.fclose())
                {
                    DCMDATA_ERROR("Unable to close bulk data file '" << bulkpath << "'");
                    return EC_CannotWriteBulkDataFile;
                }
            }

            // print BulkDataURI (the enclosing Json opener and closer are printed in class DcmPixelData)
            printBulkDataURIPrefix(out);
            if ((bulkDataURI.length() > 0) && (bulkDataURI[bulkDataURI.length()-1] != '/'))
            {
                bulkDataURI.append("/");
            }
            bulkDataURI.append(bulkname);
            DcmJsonFormat::printString(out, bulkDataURI);
            return status;
        }

        /* adjust byte order to little endian */
        Uint8 *byteValues = OFstatic_cast(Uint8 *, elem.getValue(EBO_LittleEndian));

        /* compute SHA-256 checksum */
        size_t vallen = OFstatic_cast(size_t, len);
        OFSHA256 sha256;
        Uint8 hash[32];
        sha256.update(byteValues, vallen);
        sha256.final(hash);

        /* determine filename and path */
        OFString bulkname;
        char hashstring[3];
        for (int i=0; i < 32; ++i)
        {
            OFStandard::snprintf(hashstring, sizeof(hashstring), "%02x", hash[i]);
            bulkname.append(hashstring);
        }
        if (extension) bulkname.append(extension);

        OFString bulkpath;
        getBulkDataDirectory(bulkpath);

        /* bulkpath already ends with a path separator, just add the file name */
        bulkpath.append(bulkname);

        /* check if file already exists. In this case, the file content is the same
         * we would create now since the SHA-256 checksum is the same. So we can just
         * use the existing file.
         */
        if (! OFStandard::fileExists(bulkpath))
        {
            OFFile bulkfile;
            if (! bulkfile.fopen(bulkpath.c_str(), "wb"))
            {
                DCMDATA_ERROR("Unable to create bulk data file '" << bulkpath << "'");
                return EC_CannotWriteBulkDataFile;
            }
            if (vallen != bulkfile.fwrite(byteValues, 1, vallen))
            {
                DCMDATA_ERROR("Unable to write bulk data to file '" << bulkpath << "'");
                return EC_CannotWriteBulkDataFile;
            }
            if (bulkfile.fclose())
            {
                DCMDATA_ERROR("Unable to close bulk data file '" << bulkpath << "'");
                return EC_CannotWriteBulkDataFile;
            }
        }

        /* return defined BulkDataURI associated with `tagKey` */
        printBulkDataURIPrefix(out);
        if ((bulkDataURI.length() > 0) && (bulkDataURI[bulkDataURI.length()-1] != '/'))
        {
            bulkDataURI.append("/");
        }
        bulkDataURI.append(bulkname);
        DcmJsonFormat::printString(out, bulkDataURI);
    }

    return EC_Normal;
}


OFCondition DcmJsonFormat::writeBinaryAttribute(
    STD_NAMESPACE ostream &out,
    DcmElement& elem,
    const char *extension)
{
    OFCondition result = EC_Normal;
    DcmTagKey tagkey = elem.getTag();
    Uint32 len = elem.getLength();

    /* for an empty value field, we do not need to do anything */
    if (len > 0)
    {
        if (asBulkDataURI(tagkey, len))
        {
            result = writeBulkData(out, elem, extension);
        }
        else
        {
            /* adjust byte order to little endian */
            Uint8 *byteValues = OFstatic_cast(Uint8 *, elem.getValue(EBO_LittleEndian));

            /* encode binary data as Base64 */
            printInlineBinaryPrefix(out);
            out << "\"";
            /* adjust byte order to little endian */
            OFStandard::encodeBase64(out, byteValues, OFstatic_cast(size_t, len));
            out << "\"";
        }
    }

    return result;
}


// --------------------------------------------------------------------------
// Class for formatted output
// --------------------------------------------------------------------------

DcmJsonFormatPretty::DcmJsonFormatPretty(const OFBool printMetaInfo)
: DcmJsonFormat(printMetaInfo)
, m_IndentionLevel(0)
{
}

void DcmJsonFormatPretty::printIndention(STD_NAMESPACE ostream& out)
{
    for (unsigned ui = 0; ui < m_IndentionLevel; ++ui)
        out << "  ";
}

void DcmJsonFormatPretty::increaseIndention()
{
    ++m_IndentionLevel;
}

void DcmJsonFormatPretty::decreaseIndention()
{
    assert(m_IndentionLevel);
    --m_IndentionLevel;
}

OFString DcmJsonFormatPretty::newline()
{
    return "\n";
}

OFString DcmJsonFormatPretty::space()
{
    return " ";
}

// --------------------------------------------------------------------------
// Class for unformatted output
// --------------------------------------------------------------------------

DcmJsonFormatCompact::DcmJsonFormatCompact(const OFBool printMetaInfo)
: DcmJsonFormat(printMetaInfo)
{
}

void DcmJsonFormatCompact::printIndention(STD_NAMESPACE ostream& /*out*/)
{
}

void DcmJsonFormatCompact::increaseIndention()
{
}

void DcmJsonFormatCompact::decreaseIndention()
{
}

OFString DcmJsonFormatCompact::newline()
{
    return OFString();
}

OFString DcmJsonFormatCompact::space()
{
    return OFString();
}
