/*
 *
 *  Copyright (C) 1994-2024, OFFIS e.V.
 *  All rights reserved.  See COPYRIGHT file for details.
 *
 *  This software and supporting documentation were developed by
 *
 *    OFFIS e.V.
 *    R&D Division Health
 *    Escherweg 2
 *    D-26121 Oldenburg, Germany
 *
 *
 *  Module:  dcmdata
 *
 *  Author:  Gerd Ehlers, Andrew Hewett
 *
 *  Purpose: class DcmTag
 *
 */

#include "dcmtk/config/osconfig.h"    /* make sure OS specific configuration is included first */
#include "dcmtk/dcmdata/dctag.h"
#include "dcmtk/dcmdata/dcerror.h"    /* for dcmdata error constants */
#include "dcmtk/dcmdata/dcdict.h"
#include "dcmtk/dcmdata/dcdicent.h"
#include "dcmtk/ofstd/ofstd.h"

#include <charconv>

DcmTag::DcmTag()
  : vr(EVR_UNKNOWN),
    tagName(),
    privateCreator(),
    errorFlag(EC_InvalidTag)
{
}


DcmTag::DcmTag(const DcmTagKey& akey, OFNullableStringView privCreator)
  : DcmTagKey(akey),
    vr(EVR_UNKNOWN),
    tagName(),
    privateCreator(),
    errorFlag(EC_InvalidTag)
{
    if (!privCreator.empty())
        updatePrivateCreator(privCreator);
    lookupVRinDictionary();
}


DcmTag::DcmTag(Uint16 g, Uint16 e, OFNullableStringView privCreator)
  : DcmTagKey(g, e),
    vr(EVR_UNKNOWN),
    tagName(),
    privateCreator(),
    errorFlag(EC_InvalidTag)
{
    if (!privCreator.empty())
        updatePrivateCreator(privCreator);
    lookupVRinDictionary();
}


DcmTag::DcmTag(const DcmTagKey& akey, const DcmVR& avr)
  : DcmTagKey(akey),
    vr(avr),
    tagName(),
    privateCreator(),
    errorFlag(EC_Normal)
{
}


DcmTag::DcmTag(Uint16 g, Uint16 e, const DcmVR& avr)
  : DcmTagKey(g, e),
    vr(avr),
    tagName(),
    privateCreator(),
    errorFlag(EC_Normal)
{
}


DcmTag::DcmTag(const DcmTag& tag)
  : DcmTagKey(tag),
    vr(tag.vr),
    tagName(),
    privateCreator(),
    errorFlag(tag.errorFlag)
{
    updateTagName(tag.tagName);
    updatePrivateCreator(tag.privateCreator);
}


DcmTag::DcmTag(const DcmTag& tag, const DcmVR& avr)
  : DcmTagKey(tag),
    vr(avr),
    tagName(),
    privateCreator(),
    errorFlag(tag.errorFlag)
{
    updateTagName(tag.tagName);
    updatePrivateCreator(tag.privateCreator);
}


// ********************************


DcmTag::~DcmTag()
{
    if (!tagName.empty())
        delete[] OFconst_cast(char *, tagName.data());
    if (!privateCreator.empty())
        delete[] OFconst_cast(char *, privateCreator.data());
}


// ********************************


DcmTag& DcmTag::operator=(const DcmTag& tag)
{
    if (this != &tag)
    {
        updateTagName(tag.tagName);
        updatePrivateCreator(tag.privateCreator);
        DcmTagKey::set(tag);
        vr = tag.vr;
        errorFlag = tag.errorFlag;
    }
    return *this;
}


// ********************************


OFBool DcmTag::operator==(const DcmTag& tag) const
{
    OFBool result = DcmTagKey::operator==(tag);
    if (result)
    {
         // check whether private creator identifiers are identical
        if (!privateCreator.empty() && !tag.getPrivateCreator().empty())
            result = privateCreator == tag.getPrivateCreator();
        else if (privateCreator.data() != tag.getPrivateCreator().data())
            result = OFFalse;
    }
    return result;
}


OFBool DcmTag::operator!=(const DcmTag& tag) const
{
    OFBool result = DcmTagKey::operator!=(tag);
    if (!result)
    {
         // check whether private creator identifiers are different
        if (!privateCreator.empty() && !tag.getPrivateCreator().empty())
            result = privateCreator != tag.getPrivateCreator();
        else if (privateCreator.data() != tag.getPrivateCreator().data())
            result = OFTrue;
    }
    return result;
}


// ********************************


void DcmTag::lookupVRinDictionary()
{
    const DcmDataDictionary& globalDataDict = dcmDataDict.rdlock();
    const DcmDictEntry *dictRef = globalDataDict.findEntry(*this, privateCreator);
    if (dictRef)
    {
        vr = dictRef->getVR();
        errorFlag = EC_Normal;
    }
    dcmDataDict.rdunlock();
}


// ********************************


DcmVR DcmTag::setVR(const DcmVR& avr)    // resolve ambiguous VR
{
    vr = avr;

    if (vr.isUnknown() || vr.isInvalid())
    {
        errorFlag = EC_InvalidVR;
    } else {
        errorFlag = EC_Normal;
    }
    return vr;
}


OFStringView DcmTag::getTagName()
{
    if (!tagName.empty())
        return tagName;

    OFStringView newTagName;
    const DcmDataDictionary& globalDataDict = dcmDataDict.rdlock();
    const DcmDictEntry *dictRef = globalDataDict.findEntry(*this, privateCreator);
    if (dictRef)
        newTagName=dictRef->getTagName();
    if (newTagName.empty())
        newTagName = OFStringView(DcmTag_ERROR_TagName);
    updateTagName(newTagName);
    dcmDataDict.rdunlock();

    if (!tagName.empty())
        return tagName;
    return OFStringView(DcmTag_ERROR_TagName);
}


OFBool DcmTag::isSignable() const
{
    OFBool result = isSignableTag();
    if (result)
        result = !isUnknownVR();
    return result;
}


OFBool DcmTag::isUnknownVR() const
{
    OFBool result = OFFalse;
    switch (vr.getValidEVR()) // this is the VR we're going to write in explicit VR
    {
        case EVR_UNKNOWN:     // in fact, getValidEVR() should never return the first two
        case EVR_UNKNOWN2B:
        case EVR_UN:
            result = OFTrue;
            break;
        default:
            /* nothing */
            break;
    }
    return result;
}


OFCondition DcmTag::findTagFromName(OFNullableStringView name, DcmTag &value)
{
    OFCondition result = EC_IllegalParameter;
    /* check parameters first */
    if (!name.empty())
    {
        result = EC_Normal;
        unsigned int grp = 0xffff;
        unsigned int elm = 0xffff;
        /* check whether tag name has format 'gggg,eeee' */
        OFBool hex_grp_elm = OFFalse;
        auto [ptr1, ec1] = std::from_chars(name.value().data(), name.value().data() + name.value().size(), grp, 16);
        if (ec1 == std::errc{} && ptr1 != name.value().data() + name.value().size() && *ptr1 == ',') {
            const char* second_start = ptr1 + 1;
            auto [ptr2, ec2] = std::from_chars(second_start, name.value().data() + name.value().size(), elm, 16);
            if (ec2 == std::errc{}) {
                hex_grp_elm = OFTrue;
            }
        }
        if (hex_grp_elm)
        {
            /* store resulting tag value */
            value.set(OFstatic_cast(Uint16, grp), OFstatic_cast(Uint16, elm));
            value.lookupVRinDictionary();
        } else {
            /* it is a name: look up in the dictionary */
            const DcmDataDictionary &globalDataDict = dcmDataDict.rdlock();
            const DcmDictEntry *dicent = globalDataDict.findEntry(name);
            /* store resulting tag value */
            if (dicent != NULL)
                value.setTag(dicent->getKey(), dicent->getVR(), dicent->getTagName(), dicent->getPrivateCreator());
            else
                result = EC_TagNotFound;
            dcmDataDict.rdunlock();
        }
    }
    return result;
}


OFStringView DcmTag::getPrivateCreator() const
{
    return privateCreator;
}


void DcmTag::setPrivateCreator(OFNullableStringView privCreator)
{
    // a new private creator identifier probably changes the name of the tag.
    // Enforce new dictionary lookup the next time getTagName() is called.
    updateTagName(OFStringView());
    updatePrivateCreator(privCreator);
}


void DcmTag::setTag(const DcmTagKey &key,
                    const DcmVR &avr,
                    OFNullableStringView name,
                    OFNullableStringView privCreator)
{
    set(key);
    /* the following method also sets the errorFlag */
    setVR(avr);
    updateTagName(name);
    updatePrivateCreator(privCreator);
}


void DcmTag::updateTagName(OFStringView c)
{
    if (!tagName.empty())
        delete[] tagName.data();
    if (!c.empty())
    {
        size_t buflen = c.size();
        char *buf = new char[buflen];
        memcpy(buf, c.data(), c.size());
        tagName = OFStringView(buf, buflen);
    } else
        tagName = OFStringView();
}


void DcmTag::updatePrivateCreator(OFStringView c)
{
    if (!privateCreator.empty())
        delete[] privateCreator.data();
    if (!c.empty())
    {
        size_t buflen = c.size();
        char *buf = new char[buflen];
        memcpy(buf, c.data(), c.size());
        privateCreator = OFStringView(buf, buflen);
    } else
        privateCreator = OFStringView();
}
