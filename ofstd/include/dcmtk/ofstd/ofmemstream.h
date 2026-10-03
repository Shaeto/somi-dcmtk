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

#ifndef OFMEMSTREAM_H
#define OFMEMSTREAM_H

#include "dcmtk/config/osconfig.h"    /* make sure OS specific configuration is included first */

#include "dcmtk/ofstd/ofdefine.h"    /* for DCMTK_OFSTD_EXPORT */
#include "dcmtk/ofstd/oftypes.h"     /* for OFBool */

#include <cstddef>
#include <ostream>
#include <streambuf>


/* ------------------------- OFMemoryBufferStreamBuf ------------------------- */

/** A std::streambuf that writes data into a dynamically growable memory buffer.
 *  The buffer starts with an initial size and grows in configurable increments
 *  as soon as more space is required.
 *
 *  The buffer is written via a std::ostream. The underlying memory can be
 *  inspected without releasing it, or detached (ownership transferred to the
 *  caller) once all data has been written.
 */
class DCMTK_OFSTD_EXPORT OFMemoryBufferStreamBuf : public std::streambuf
{
public:
    /** constructor
     *  @param initialSize   initial buffer capacity in bytes
     *  @param incrementSize amount of bytes by which the buffer is grown once
     *                       the current capacity is exhausted
     */
    OFMemoryBufferStreamBuf(size_t initialSize, size_t incrementSize);

    /** destructor, releases the internal buffer if it was not detached */
    virtual ~OFMemoryBufferStreamBuf();

    /** number of bytes currently stored in the buffer (i.e. written so far) */
    size_t size() const;

    /** current capacity of the buffer in bytes */
    size_t capacity() const;

    /** pointer to the internal buffer, or OFnullptr if empty; valid only while
     *  the buffer has not been detached. The pointer points to at least
     *  size() usable bytes.
     */
    const char* data() const;

    /** detach the internal buffer, transferring ownership to the caller.
     *  Afterwards the stream is empty and must no longer be written to.
     *  @param length out-parameter receiving the number of bytes that have
     *                been written into the returned buffer
     *  @return pointer to the buffer that now belongs to the caller. The caller
     *          is responsible for releasing it with free(). Returns OFnullptr
     *          if nothing has been written or the buffer was already detached.
     */
    char* detach(size_t& length);

    /** reset the stream to its initial state while keeping the already allocated
     *  memory buffer. The current capacity is preserved (no reallocation is
     *  performed) and the previous contents are left untouched; the write
     *  position and the number of written bytes are reset to zero and new data
     *  overwrites the buffer from the beginning. The detached flag is cleared so
     *  that the stream becomes writable again; however, if the buffer was
     *  detached (ownership transferred away), it cannot be recovered and the
     *  stream stays empty.
     */
    void reset();

protected:
    /** implements the streambuf overflow handler (called when the put area is full) */
    virtual int_type overflow(int_type c);

    /** optimized bulk write handler */
    virtual std::streamsize xsputn(const char* s, std::streamsize n);

    /** move the put pointer to an absolute position (used by seekp/tellp) */
    virtual pos_type seekpos(pos_type pos, std::ios_base::openmode which);

    /** move the put pointer relative to the begin, current or end position */
    virtual pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode which);

private:
    /// grow the buffer so that at least totalSize bytes are available
    bool ensureCapacity(size_t totalSize);

    /// reset the put area after the buffer has been (re)allocated
    void setPutArea();

    /// internal buffer, allocated with malloc()/realloc()
    char* buffer_;
    /// current capacity of the buffer_ allocation
    size_t capacity_;
    /// growth increment in bytes
    size_t increment_;
    /// true once the buffer has been detached; writes are then rejected
    OFBool detached_;
    /// current write position as an offset into buffer_ (independent of pptr)
    size_t pos_;
    /// high-water mark: number of bytes that have actually been written
    size_t size_;
};


/* ----------------------- OFMemoryBufferOutputStream ------------------------ */

/** A std::ostream that writes all data into a dynamically growable memory buffer.
 *
 *  Typical usage:
 *  @code
 *    OFMemoryBufferOutputStream out(4096, 1024); // 4 KiB initial, 1 KiB growth
 *    out << "hello " << 42;
 *    size_t len = 0;
 *    char* buf = out.detach(len);
 *    // ... use buf[0..len) ...
 *    free(buf);
 *  @endcode
 */
class DCMTK_OFSTD_EXPORT OFMemoryBufferOutputStream : public std::ostream
{
public:
    /** constructor
     *  @param initialSize   initial buffer capacity in bytes (default: 4096)
     *  @param incrementSize amount of bytes by which the buffer is grown once
     *                       the current capacity is exhausted (default: 1024)
     */
    explicit OFMemoryBufferOutputStream(
        size_t initialSize = 4096,
        size_t incrementSize = 1024);

    /** destructor */
    virtual ~OFMemoryBufferOutputStream();

    /** number of bytes currently stored in the buffer (i.e. written so far) */
    size_t size() const;

    /** current capacity of the buffer in bytes */
    size_t capacity() const;

    /** pointer to the internal buffer, or OFnullptr if empty; valid only while
     *  the buffer has not been detached.
     */
    const char* data() const;

    /** detach the internal buffer, transferring ownership to the caller.
     *  Afterwards the stream is empty and must no longer be written to.
     *  @param length out-parameter receiving the number of bytes that have
     *                been written into the returned buffer
     *  @return pointer to the buffer that now belongs to the caller. The caller
     *          is responsible for releasing it with free(). Returns OFnullptr
     *          if nothing has been written or the buffer was already detached.
     */
    char* detach(size_t& length);

    /** reset the stream to its initial state while keeping the already allocated
     *  memory buffer (see OFMemoryBufferStreamBuf::reset()). The stream error
     *  flags (failbit/badbit/eofbit) are cleared so that the stream can be
     *  written to again.
     */
    void reset();

    /** access the underlying streambuf, e.g. to call data() directly */
    OFMemoryBufferStreamBuf* rdbuf() const;

private:
    /// the actual buffer implementation
    OFMemoryBufferStreamBuf bufferBuf_;
};


#endif /* OFMEMSTREAM_H */