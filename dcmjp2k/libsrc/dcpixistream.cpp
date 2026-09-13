/*
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Copyright (C) 2026 Evgeny Sabelskiy <evgeny.sabelskiy@yandex.ru>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://gnu.org>.
 * ---
 * This file is based on source code from DCMTK (DICOM Toolkit),
 * Copyright (C) 1994-2026, OFFIS e.V. All rights reserved.
 */

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofcast.h"   /* for OFreinterpret_cast */
#include "dcmtk/ofstd/ofstream.h" /* for STD_NAMESPACE streambuf */

#include "dcmtk/dcmdata/dcpixseq.h" /* for class DcmPixelSequence */
#include "dcmtk/dcmdata/dcpxitem.h" /* for class DcmPixelItem */

#include <string.h> /* for memcpy */

#include "dcpixistream.h"

DcmPixelItemStreamBuf::DcmPixelItemStreamBuf(DcmPixelSequence* pixSeq, unsigned long startItem, unsigned long endItem)
: m_pixSeq(pixSeq)
, m_startItem(startItem)
, m_totalLen(0)
, m_absPos(0)
{
    // pre-compute the cumulative byte offsets of every item in the range.
    // This maps an absolute byte offset to the item that contains it and
    // enables random-access positioning (seekoff/seekpos).
    unsigned long count = 0;
    if (m_pixSeq && (endItem > startItem))
    {
        const unsigned long seqCard = m_pixSeq->card();
        const unsigned long lastItem = (endItem <= seqCard) ? endItem : seqCard;
        count = (lastItem > startItem) ? (lastItem - startItem) : 0;
    }

    m_itemOffsets.reserve(count + 1);
    m_itemOffsets.push_back(0);

    unsigned long running = 0;
    for (unsigned long i = 0; i < count; ++i)
    {
        DcmPixelItem* pixItem = NULL;
        unsigned long itemLen = 0;
        // getItem() with the requested number; failures are treated as
        // zero-length entries so the stream simply skips them.
        if (m_pixSeq && m_pixSeq->getItem(pixItem, m_startItem + i).good() && pixItem)
            itemLen = pixItem->getLength();
        running += itemLen;
        m_itemOffsets.push_back(running);
    }
    m_totalLen = running;

    setg(NULL, NULL, NULL);
}

DcmPixelItemStreamBuf::~DcmPixelItemStreamBuf()
{
}

DcmPixelItemStreamBuf::int_type DcmPixelItemStreamBuf::underflow()
{
    // if the current get area already holds a readable byte, return it
    if (gptr() && (gptr() < egptr()))
        return traits_type::to_int_type(*gptr());

    // get area exhausted (or empty): no more data beyond the end of the range
    if (m_absPos >= m_totalLen)
        return traits_type::eof();

    // (re)install the get area for the current absolute position
    if (loadItemAtPosition() && gptr() && (gptr() < egptr()))
        return traits_type::to_int_type(*gptr());

    return traits_type::eof();
}

DcmPixelItemStreamBuf::int_type DcmPixelItemStreamBuf::uflow()
{
    if (underflow() == traits_type::eof())
        return traits_type::eof();

    // copy the current character first, then advance both pointers
    const char* p = gptr();
    int_type c = traits_type::to_int_type(*p);
    gbump(1);
    ++m_absPos;
    return c;
}

STD_NAMESPACE streamsize DcmPixelItemStreamBuf::xsgetn(char* s, STD_NAMESPACE streamsize n)
{
    STD_NAMESPACE streamsize got = 0;
    while (got < n)
    {
        if (gptr() && (gptr() < egptr()))
        {
            const STD_NAMESPACE streamsize avail = egptr() - gptr();
            const STD_NAMESPACE streamsize take = (avail < (n - got)) ? avail : (n - got);
            memcpy(s + got, gptr(), static_cast<size_t>(take));
            gbump(take);
            got += take;
            m_absPos += static_cast<unsigned long>(take);
        }
        else if (underflow() == traits_type::eof())
        {
            break;  // no more data available
        }
    }
    return got;
}

DcmPixelItemStreamBuf::pos_type DcmPixelItemStreamBuf::seekoff(
    off_type off, STD_NAMESPACE ios::seekdir way, STD_NAMESPACE ios::openmode which)
{
    // positioning is only meaningful for the input side
    if (!(which & STD_NAMESPACE ios::in))
        return pos_type(off_type(-1));

    long newPos = -1;
    switch (way)
    {
        case STD_NAMESPACE ios::beg:
            newPos = static_cast<long>(off);
            break;
        case STD_NAMESPACE ios::cur:
            newPos = static_cast<long>(m_absPos) + static_cast<long>(off);
            break;
        case STD_NAMESPACE ios::end:
            newPos = static_cast<long>(m_totalLen) + static_cast<long>(off);
            break;
        default:
            return pos_type(off_type(-1));
    }

    if (newPos < 0 || static_cast<unsigned long>(newPos) > m_totalLen)
        return pos_type(off_type(-1));  // position outside the valid range

    m_absPos = static_cast<unsigned long>(newPos);
    installGetArea();
    return pos_type(static_cast<off_type>(m_absPos));
}

DcmPixelItemStreamBuf::pos_type DcmPixelItemStreamBuf::seekpos(pos_type pos, STD_NAMESPACE ios::openmode which)
{
    return seekoff(static_cast<off_type>(pos), STD_NAMESPACE ios::beg, which);
}

OFBool DcmPixelItemStreamBuf::loadItemAtPosition()
{
    // find the last relative index whose start offset is <= m_absPos.
    // Using the "last" match avoids landing on a leading zero-length item.
    if (m_itemOffsets.empty())
        return OFFalse;

    unsigned long lo = 0;
    unsigned long hi = m_itemOffsets.size();  // one past the last valid index
    while (lo < hi)
    {
        const unsigned long mid = lo + ((hi - lo) / 2);
        if (m_itemOffsets[mid] <= m_absPos)
            lo = mid + 1;
        else
            hi = mid;
    }
    // lo is the first index with offset > m_absPos, so lo-1 is the target
    if (lo == 0)
        return OFFalse;  // should not happen since offset[0] == 0

    const unsigned long relIndex = lo - 1;
    if (relIndex >= m_itemOffsets.size() - 1)
        return OFFalse;

    const unsigned long within = m_absPos - m_itemOffsets[relIndex];

    DcmPixelItem* pixItem = NULL;
    if (!m_pixSeq || m_pixSeq->getItem(pixItem, m_startItem + relIndex).bad() || !pixItem)
        return OFFalse;

    Uint8* data = NULL;
    if (pixItem->getUint8Array(data).bad() || !data)
        return OFFalse;

    const unsigned long itemLen = m_itemOffsets[relIndex + 1] - m_itemOffsets[relIndex];
    if (within >= itemLen)
        return OFFalse;

    char* begin = OFreinterpret_cast(char*, data);
    setg(begin, begin + within, begin + itemLen);
    return OFTrue;
}

void DcmPixelItemStreamBuf::installGetArea()
{
    // drop the current get area; the next read re-installs it via
    // loadItemAtPosition() from the (already updated) m_absPos.
    setg(NULL, NULL, NULL);
}

DcmPixelItemStream::DcmPixelItemStream(DcmPixelSequence* pixSeq, unsigned long startItem, unsigned long endItem)
: STD_NAMESPACE istream(new DcmPixelItemStreamBuf(pixSeq, startItem, endItem))
{
}

DcmPixelItemStream::~DcmPixelItemStream()
{
    // release the streambuf owned by the istream base class
    delete rdbuf();
}

unsigned long DcmPixelItemStream::getTotalLength() const
{
    const DcmPixelItemStreamBuf* buf = OFstatic_cast(const DcmPixelItemStreamBuf*, rdbuf());
    return (buf != NULL) ? buf->getTotalLength() : 0;
}