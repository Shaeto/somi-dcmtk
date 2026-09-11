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
 *
 *  Purpose: Implementation of a std::ostream writing into a dynamically
 *           growable memory buffer.
 *
 */

#include "dcmtk/config/osconfig.h"     /* make sure OS specific configuration is included first */

#include "dcmtk/ofstd/ofmemstream.h"
#include "dcmtk/ofstd/ofstdinc.h"

#include <cstdlib>
#include <cstring>


/* ------------------------- OFMemoryBufferStreamBuf ------------------------- */

OFMemoryBufferStreamBuf::OFMemoryBufferStreamBuf(size_t initialSize, size_t incrementSize)
    : std::streambuf()
    , buffer_(OFnullptr)
    , capacity_(0)
    , increment_(incrementSize > 0 ? incrementSize : 1)
    , detached_(OFFalse)
    , pos_(0)
    , size_(0)
{
    if (initialSize > 0 && !ensureCapacity(initialSize))
    {
        // allocation failed, leave the buffer empty; the stream will not work
        return;
    }
    setPutArea();
}


OFMemoryBufferStreamBuf::~OFMemoryBufferStreamBuf()
{
    free(buffer_);
}


size_t OFMemoryBufferStreamBuf::size() const
{
    // high-water mark: the largest number of bytes that have been written so far
    return size_;
}


size_t OFMemoryBufferStreamBuf::capacity() const
{
    return capacity_;
}


const char* OFMemoryBufferStreamBuf::data() const
{
    return buffer_;
}


char* OFMemoryBufferStreamBuf::detach(size_t& length)
{
    if (buffer_ == OFnullptr)
    {
        length = 0;
        return OFnullptr;
    }
    length = size_;
    char* result = buffer_;
    buffer_ = OFnullptr;
    capacity_ = 0;
    pos_ = 0;
    size_ = 0;
    detached_ = OFTrue;
    setp(OFnullptr, OFnullptr);  // invalidate the put area: no more writes allowed
    return result;
}


void OFMemoryBufferStreamBuf::reset()
{
    pos_ = 0;
    size_ = 0;
    detached_ = OFFalse;
    if (buffer_ == OFnullptr)
    {
        // the buffer was detached (ownership transferred) and cannot be recovered;
        // the stream stays empty and unusable for writes
        setp(OFnullptr, OFnullptr);
        return;
    }
    setPutArea();
}


OFMemoryBufferStreamBuf::int_type OFMemoryBufferStreamBuf::overflow(int_type c)
{
    if (detached_)
        return traits_type::eof();
    // grow the buffer so that at least one more byte fits at the current position
    if (!ensureCapacity(pos_ + 1))
    {
        // allocation failure: report EOF so the stream fails
        setp(OFnullptr, OFnullptr);
        return traits_type::eof();
    }
    // reposition the put pointer to the current write position
    setPutArea();
    pbump(pos_);
    if (c != traits_type::eof())
    {
        // store the overflow character
        *pptr() = static_cast<char>(traits_type::to_char_type(c));
        pbump(1);
        ++pos_;
        if (pos_ > size_)
            size_ = pos_;
    }
    return c;
}


std::streamsize OFMemoryBufferStreamBuf::xsputn(const char* s, std::streamsize n)
{
    if (detached_ || s == OFnullptr || n <= 0)
        return 0;

    const size_t total = pos_ + OFstatic_cast(size_t, n);

    if (!ensureCapacity(total))
    {
        setp(OFnullptr, OFnullptr);
        return 0;
    }
    // reposition the put pointer to the current write position
    setPutArea();
    pbump(pos_);
    std::memcpy(buffer_ + pos_, s, OFstatic_cast(size_t, n));
    pos_ += OFstatic_cast(size_t, n);
    if (pos_ > size_)
        size_ = pos_;
    return n;
}


bool OFMemoryBufferStreamBuf::ensureCapacity(size_t totalSize)
{
    if (totalSize <= capacity_)
        return true;

    size_t newCapacity = capacity_ == 0 ? 0 : capacity_;
    // grow in increments of increment_ until we reach totalSize
    while (newCapacity < totalSize)
    {
        if (newCapacity > totalSize - increment_)
        {
            // avoid overflow: jump directly to the required size
            newCapacity = totalSize;
            break;
        }
        newCapacity += increment_;
    }

    char* newBuffer = OFstatic_cast(char*, std::realloc(buffer_, newCapacity));
    if (newBuffer == OFnullptr)
        return false;

    buffer_ = newBuffer;
    capacity_ = newCapacity;
    return true;
}


void OFMemoryBufferStreamBuf::setPutArea()
{
    // the put area spans [buffer_, buffer_+capacity_); pptr starts at the
    // current write position, which is set by the caller via pbump().
    setp(buffer_, buffer_ + capacity_);
}


OFMemoryBufferStreamBuf::pos_type OFMemoryBufferStreamBuf::seekpos(
    pos_type pos,
    std::ios_base::openmode which)
{
    // only repositioning the write position is supported
    if (detached_ || !(which & std::ios_base::out))
        return pos_type(off_type(-1));

    if (pos < 0)
        return pos_type(off_type(-1));

    // grow the buffer so that the target position is addressable, even if it
    // lies beyond the currently written data (the gap remains unwritten)
    if (!ensureCapacity(OFstatic_cast(size_t, pos)))
        return pos_type(off_type(-1));

    pos_ = OFstatic_cast(size_t, pos);
    setPutArea();
    pbump(pos_);
    return pos_type(pos_);
}


OFMemoryBufferStreamBuf::pos_type OFMemoryBufferStreamBuf::seekoff(
    off_type off,
    std::ios_base::seekdir dir,
    std::ios_base::openmode which)
{
    // only repositioning the write position is supported
    if (detached_ || !(which & std::ios_base::out))
        return pos_type(off_type(-1));

    off_type target;
    switch (dir)
    {
        case std::ios_base::beg:
            target = off;
            break;
        case std::ios_base::cur:
            target = OFstatic_cast(off_type, pos_) + off;
            break;
        case std::ios_base::end:
            target = OFstatic_cast(off_type, size_) + off;
            break;
        default:
            return pos_type(off_type(-1));
    }

    if (target < 0)
        return pos_type(off_type(-1));

    // grow the buffer so that the target position is addressable
    if (!ensureCapacity(OFstatic_cast(size_t, target)))
        return pos_type(off_type(-1));

    pos_ = OFstatic_cast(size_t, target);
    setPutArea();
    pbump(pos_);
    return pos_type(pos_);
}


/* ----------------------- OFMemoryBufferOutputStream ------------------------ */

OFMemoryBufferOutputStream::OFMemoryBufferOutputStream(
    size_t initialSize,
    size_t incrementSize)
    : std::ostream(&bufferBuf_)
    , bufferBuf_(initialSize, incrementSize)
{
}


OFMemoryBufferOutputStream::~OFMemoryBufferOutputStream()
{
}


size_t OFMemoryBufferOutputStream::size() const
{
    return bufferBuf_.size();
}


size_t OFMemoryBufferOutputStream::capacity() const
{
    return bufferBuf_.capacity();
}


const char* OFMemoryBufferOutputStream::data() const
{
    return bufferBuf_.data();
}


char* OFMemoryBufferOutputStream::detach(size_t& length)
{
   return bufferBuf_.detach(length);
}


void OFMemoryBufferOutputStream::reset()
{
   // reset the underlying buffer (keep its memory allocation) and clear any
   // stream error flags so that the stream can be written to again
   bufferBuf_.reset();
   clear();
}


OFMemoryBufferStreamBuf* OFMemoryBufferOutputStream::rdbuf() const
{
    return OFconst_cast(OFMemoryBufferStreamBuf*, &bufferBuf_);
}