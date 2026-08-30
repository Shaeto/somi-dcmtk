/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Copyright 2026 Evgeny Sabelskiy <evgeny.sabelskiy@yandex.ru>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 * ---
 * This file is based on source code from DCMTK (DICOM Toolkit),
 * Copyright (C) 1994-2026, OFFIS e.V. All rights reserved.
 */

#ifndef SOMI_DCMTK_DCPIXISTREAM_H
#define SOMI_DCMTK_DCPIXISTREAM_H

#include "dcmtk/config/osconfig.h"
#include "dcmtk/ofstd/ofstream.h" /* for STD_NAMESPACE streambuf / istream */
#include "dcmtk/ofstd/ofstring.h" /* for OFString */
#include "dcmtk/ofstd/ofvector.h" /* for OFVector */

class DcmPixelSequence;

/** A std::streambuf that serves the raw payload of a range of DICOM pixel
 *  items as one continuous byte stream with full random-access positioning.
 *
 *  The items are obtained through DcmPixelSequence::getItem(). No data is
 *  copied: the streambuf's get area points directly into the value buffer of
 *  the currently active pixel item, and transparently advances to the next
 *  item once the current one has been fully consumed. A "range of num" is
 *  specified as [startItem, endItem), i.e. a half-open interval of item
 *  numbers.
 *
 *  Seeking is supported by pre-computing the cumulative length of all items
 *  in the range, which maps an absolute byte offset to the corresponding
 *  pixel item. seekg()/tellg() are therefore fully functional.
 */
class DcmPixelItemStreamBuf : public STD_NAMESPACE streambuf
{
public:
    /** constructor.
     *  @param pixSeq pointer to the pixel sequence that holds the fragments.
     *    The sequence must outlive this object (the streambuf does not take
     *    ownership).
     *  @param startItem number of the first pixel item to read (inclusive)
     *  @param endItem number one past the last pixel item to read (exclusive).
     *    Pass pixSeq->card() to read all remaining items starting at startItem.
     */
    DcmPixelItemStreamBuf(DcmPixelSequence* pixSeq, unsigned long startItem, unsigned long endItem);

    /// destructor
    virtual ~DcmPixelItemStreamBuf();

    /** return the total number of bytes in the covered range. */
    unsigned long getTotalLength() const
    {
        return m_totalLen;
    }

protected:
    /// @copydoc std::basic_streambuf::underflow
    virtual int_type underflow();

    /// @copydoc std::basic_streambuf::uflow
    virtual int_type uflow();

    /// @copydoc std::basic_streambuf::xsgetn
    virtual STD_NAMESPACE streamsize xsgetn(char* s, STD_NAMESPACE streamsize n);

    /// @copydoc std::basic_streambuf::seekoff
    virtual pos_type seekoff(off_type off, STD_NAMESPACE ios::seekdir way, STD_NAMESPACE ios::openmode which);

    /// @copydoc std::basic_streambuf::seekpos
    virtual pos_type seekpos(pos_type pos, STD_NAMESPACE ios::openmode which);

private:
    /// explicitly disallow copying
    DcmPixelItemStreamBuf(const DcmPixelItemStreamBuf&);

    /// explicitly disallow assignment
    DcmPixelItemStreamBuf& operator=(const DcmPixelItemStreamBuf&);

    /** load the pixel item that contains the current absolute position and
     *  install its value buffer as the get area, positioned at m_absPos.
     *  @return OFTrue if a readable byte is available at the current position,
     *    OFFalse otherwise (e.g. payload not loaded or position out of range)
     */
    OFBool loadItemAtPosition();

    /** relocate the get area to the absolute position m_absPos. */
    void installGetArea();

    DcmPixelSequence* m_pixSeq;             ///< underlying pixel sequence (not owned)
    unsigned long m_startItem;              ///< number of the first pixel item covered
    OFVector<unsigned long> m_itemOffsets;  ///< cumulative byte offsets (size = count + 1)
    unsigned long m_totalLen;               ///< total number of bytes in the range
    unsigned long m_absPos;                 ///< current absolute read position (0..m_totalLen)
};

/** A std::istream that reads the concatenated payload of a range of DICOM
 *  pixel items (obtained via DcmPixelSequence::getItem()) as if they formed a
 *  single contiguous buffer. Full positioning via seekg()/tellg() is
 *  supported.
 */
class DcmPixelItemStream : public STD_NAMESPACE istream
{
public:
    /** constructor.
     *  @param pixSeq pointer to the pixel sequence that holds the fragments.
     *    The sequence must outlive this stream (the stream does not take
     *    ownership).
     *  @param startItem number of the first pixel item to read (inclusive)
     *  @param endItem number one past the last pixel item to read (exclusive).
     *    Pass pixSeq->card() to read all remaining items starting at startItem.
     */
    DcmPixelItemStream(DcmPixelSequence* pixSeq, unsigned long startItem, unsigned long endItem);

    /// destructor (releases the internally owned streambuf)
    virtual ~DcmPixelItemStream();

    /** convenience accessor for the total length of the covered range. */
    unsigned long getTotalLength() const;

private:
    /// explicitly disallow copying
    DcmPixelItemStream(const DcmPixelItemStream&);

    /// explicitly disallow assignment
    DcmPixelItemStream& operator=(const DcmPixelItemStream&);
};

#endif /* SOMI_DCMTK_DCPIXISTREAM_H */