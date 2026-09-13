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

#include "test_data.h"
#include <vector>

int main()
{
    // Вектор конфигураций, теперь включающий как однокадровые, так и двухкадровые файлы
    const std::vector<somi::test::DicomConfig> target_files = { // MONOCHROME2 (со знаками и без, 1 и 2 фрейма)
        { "sample_MONOCHROME2_u8_1f.dcm", "MONOCHROME2", 8, 8, 7, 0, 1, 0, 1 },
        { "sample_MONOCHROME2_u8_2f.dcm", "MONOCHROME2", 8, 8, 7, 0, 1, 0, 2 },
        { "sample_MONOCHROME2_s8_1f.dcm", "MONOCHROME2", 8, 8, 7, 1, 1, 0, 1 },
        { "sample_MONOCHROME2_s8_2f.dcm", "MONOCHROME2", 8, 8, 7, 1, 1, 0, 2 },
        { "sample_MONOCHROME2_u16_1f.dcm", "MONOCHROME2", 16, 16, 15, 0, 1, 0, 1 },
        { "sample_MONOCHROME2_u16_2f.dcm", "MONOCHROME2", 16, 16, 15, 0, 1, 0, 2 },
        { "sample_MONOCHROME2_s16_1f.dcm", "MONOCHROME2", 16, 16, 15, 1, 1, 0, 1 },
        { "sample_MONOCHROME2_s16_2f.dcm", "MONOCHROME2", 16, 16, 15, 1, 1, 0, 2 },
        { "sample_MONOCHROME2_u12_1f.dcm", "MONOCHROME2", 16, 12, 11, 0, 1, 0, 1 },
        { "sample_MONOCHROME2_s12_2f.dcm", "MONOCHROME2", 16, 12, 11, 1, 1, 0, 2 },

        // MONOCHROME1 (со знаками и без, 1 и 2 фрейма)
        { "sample_MONOCHROME1_u8_1f.dcm", "MONOCHROME1", 8, 8, 7, 0, 1, 0, 1 },
        { "sample_MONOCHROME1_u8_2f.dcm", "MONOCHROME1", 8, 8, 7, 0, 1, 0, 2 },
        { "sample_MONOCHROME1_s8_1f.dcm", "MONOCHROME1", 8, 8, 7, 1, 1, 0, 1 },
        { "sample_MONOCHROME1_s8_2f.dcm", "MONOCHROME1", 8, 8, 7, 1, 1, 0, 2 },
        { "sample_MONOCHROME1_u16_1f.dcm", "MONOCHROME1", 16, 16, 15, 0, 1, 0, 1 },
        { "sample_MONOCHROME1_u16_2f.dcm", "MONOCHROME1", 16, 16, 15, 0, 1, 0, 2 },
        { "sample_MONOCHROME1_s16_1f.dcm", "MONOCHROME1", 16, 16, 15, 1, 1, 0, 1 },
        { "sample_MONOCHROME1_s16_2f.dcm", "MONOCHROME1", 16, 16, 15, 1, 1, 0, 2 },
        { "sample_MONOCHROME1_u12_2f.dcm", "MONOCHROME1", 16, 12, 11, 0, 1, 0, 2 },
        { "sample_MONOCHROME1_s12_1f.dcm", "MONOCHROME1", 16, 12, 11, 1, 1, 0, 1 },

        { "sample_MONOCHROME2_u12_shift_1f.dcm", "MONOCHROME2", 16, 12, 15, 0, 1, 0, 1 },
        { "sample_MONOCHROME2_s12_shift_1f.dcm", "MONOCHROME2", 16, 12, 15, 1, 1, 0, 1 },
        { "sample_MONOCHROME1_u12_shift_1f.dcm", "MONOCHROME1", 16, 12, 15, 0, 1, 0, 1 },
        { "sample_MONOCHROME1_s12_shift_1f.dcm", "MONOCHROME1", 16, 12, 15, 1, 1, 0, 1 },

        // ЦВЕТНЫЕ ФОРМАТЫ (2 фрейма)
        { "sample_RGB_888_2f.dcm", "RGB", 8, 8, 7, 0, 3, 0, 2 },
        { "sample_PALETTE_COLOR_2f.dcm", "PALETTE COLOR", 8, 8, 7, 0, 1, 0, 2 },

        // ЦВЕТНЫЕ ФОРМАТЫ: YBR_FULL (1 и 2 фрейма)
        { "sample_YBR_FULL_888_1f.dcm", "YBR_FULL", 8, 8, 7, 0, 3, 0, 1 },
        { "sample_YBR_FULL_888_2f.dcm", "YBR_FULL", 8, 8, 7, 0, 3, 0, 2 }
    };

    std::cout << "Запуск генерации тестовых файлов...\n";

    for (const auto& config : target_files)
    {
        std::unique_ptr<DcmFileFormat> dff;
        OFCondition cond = create_dicom_file(config, dff);
        if (cond.bad())
        {
            std::cerr << "Ошибка генерации: " << cond.text() << std::endl;
            return -1;
        }
        cond = dff->saveFile(config.filename.c_str(), EXS_LittleEndianExplicit);
        if (cond.bad())
        {
            std::cerr << "Ошибка записи в " << config.filename << ": " << cond.text() << std::endl;
            return -1;
        }
    }

    return 0;
}
