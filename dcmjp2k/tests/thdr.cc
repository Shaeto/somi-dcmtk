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
 */

#include "dcmtk/ofstd/oftest.h"
#include "dcmtk/ofstd/ofdiag.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"  /* for dcmjp2k typedefs */
#include "dcmtk/dcmjp2k/djdecode.h"  /* for class DJ2KDecoderRegistration */
#include "dcmtk/dcmjp2k/djencode.h"  /* for class DJ2KEncoderRegistration */
#include "dcmtk/dcmjp2k/invocable.h" /* for somi::scope_guard */

// Минимальный валидный кодовый поток J2K
constexpr std::uint8_t j2k_minimal_header[] = {
    // 1. SOC (Start of Codestream)
    0xFF,
    0x4F,

    // 2. SIZ (Image and tile size)
    0xFF,
    0x51,
    0x00,
    0x29,  // Длина SIZ сегмента (41 байт)
    0x00,
    0x00,  // Rsiz
    0x00,
    0x00,
    0x00,
    0x10,  // Xsiz = 16
    0x00,
    0x00,
    0x00,
    0x10,  // Ysiz = 16
    0x00,
    0x00,
    0x00,
    0x00,  // XOsiz = 0
    0x00,
    0x00,
    0x00,
    0x00,  // YOsiz = 0
    0x00,
    0x00,
    0x00,
    0x10,  // XTsiz = 16
    0x00,
    0x00,
    0x00,
    0x10,  // YTsiz = 16
    0x00,
    0x00,
    0x00,
    0x00,  // XTOsiz = 0
    0x00,
    0x00,
    0x00,
    0x00,  // YTOsiz = 0
    0x00,
    0x01,  // Csiz = 1 (1 компонент)
    0x07,  // Ssiz = 7 (8-bit, unsigned)
    0x01,  // XRsiz = 1
    0x01,  // YRsiz = 1

    // 3. COD (Coding style default) - Критично для Grok
    0xFF,
    0x52,
    0x00,
    0x0C,  // Длина сегмента COD (12 байт)
    0x00,  // Scod (Без деления на precinct, без SOP/EPH)
    0x00,  // SGcod: Progression order (0 = LRCP)
    0x00,
    0x01,  // SGcod: Number of layers = 1
    0x00,  // SGcod: Multiple component transform = 0
    0x01,  // SPcod: Number of decomposition levels = 1
    0x02,  // SPcod: Code-block width (exponent 2 + 2 = 4 -> 16)
    0x02,  // SPcod: Code-block height (exponent 2 + 2 = 4 -> 16)
    0x00,  // SPcod: Code-block style = 0
    0x00,  // SPcod: Wavelet filter (0 = 9x7 irreversible)

    // 4. QCD (Quantization default) - Критично для Grok
    0xFF,
    0x5C,
    0x00,
    0x07,  // Длина сегмента QCD (7 байт)
    0x20,  // Sqcd (Префикс квантования: no quantization, 5 бит экспоненты)
    0x40,
    0x48,
    0x48,
    0x48,  // Шаги квантования для поддиапазонов (LL, HL, LH, HH)

    // 5. SOT (Start of Tile-part) - Сигнализирует о начале данных
    0xFF,
    0x90,
    0x00,
    0x0A,  // Длина SOT (10 байт)
    0x00,
    0x00,  // Isot: Индекс тайла = 0
    0x00,
    0x00,
    0x00,
    0x16,  // Psot: Длина тайла от SOT до SOD (22 байта)
    0x00,  // TPsot: Индекс части тайла = 0
    0x01,  // TNsot: Количество частей тайла = 1

    // 6. SOD (Start of Data) - Пустой маркер, за которым идут данные пакетов
    0xFF,
    0x93,

    // Минимальный фейковый байт данных пакета (Grok ожидает увидеть тело пакета, если объявлен Psot)
    0x00,
    0x00,
    0x00,
    0x00,

    // 7. EOC (End of Codestream) - Правильное завершение стрима
    0xFF,
    0xD9
};

OFTEST(dcmjp2k_read_hdr)
{
    // register global JPEG-2000 decompression codecs
    DJ2KDecoderRegistration::registerCodecs();

    // register global JPEG-2000 compression codecs
    DJ2KEncoderRegistration::registerCodecs();

    // create an object for automatic codec deregistration
    somi::scope_guard codecs_cleanup_guard(
        []()
        {
            DJ2KDecoderRegistration::cleanup();
            DJ2KEncoderRegistration::cleanup();
        });

    unsigned int width;
    unsigned int height;
    unsigned int num_components;
    bool sgnd;

    unsigned int prec = DcmJp2kHelper::guessStreamBitness(
        reinterpret_cast<const void*>(j2k_minimal_header), sizeof(j2k_minimal_header), width, height, num_components, sgnd);

    OFCHECK_EQUAL(prec, 8);
    OFCHECK_EQUAL(width, 16);
    OFCHECK_EQUAL(height, 16);
    OFCHECK_EQUAL(num_components, 1);
    OFCHECK_EQUAL(sgnd, false);
}
