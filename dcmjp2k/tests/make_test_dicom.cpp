#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <ranges>
#include <concepts>
#include <span>
#include <cstdint>

// DCMTK Headers
#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dcfilefo.h"
#include "dcmtk/dcmdata/dcdeftag.h"
#include "dcmtk/dcmdata/dcdatset.h"
#include "dcmtk/dcmdata/dcuid.h"

// Константы геометрии одного фрейма
constexpr uint16_t ROWS = 64;
constexpr uint16_t COLS = 64;
constexpr size_t FRAME_PIXEL_COUNT = ROWS * COLS;

// Концепт для типов пикселей
template<typename T>
concept PixelType = std::integral<T> && (sizeof(T) == 1 || sizeof(T) == 2);

// Обновленная структура параметров конфигурации DICOM-файла
struct DicomConfig
{
    std::string filename;
    std::string photometricInterpretation;  // MONOCHROME1, MONOCHROME2, RGB, PALETTE COLOR, YBR_FULL
    uint16_t bitsAllocated;
    uint16_t bitsStored;
    uint16_t highBit;
    uint16_t pixelRepresentation;  // 0 = Unsigned, 1 = Signed
    uint16_t samplesPerPixel;      // 1 для ЧБ и Палитры, 3 для RGB/YBR
    uint16_t planarConfiguration;  // 0 = Interleaved, 1 = Planar
    int32_t numberOfFrames;        // Количество фреймов: 1 или 2 (строка в DICOM, тип IS)
};

// Вспомогательная функция для заполнения базовых метаданных
void populate_basic_tags(DcmDataset* dataset)
{
    char uidBuffer[128];

    dataset->putAndInsertString(DCM_PatientName, "Test^PixelFormats");
    dataset->putAndInsertString(DCM_PatientID, "123456-2026");
    dataset->putAndInsertString(DCM_PatientBirthDate, "19800101");
    dataset->putAndInsertString(DCM_PatientSex, "O");
    dataset->putAndInsertString(DCM_StudyInstanceUID, "1.2.643.2.133.3.8.1.12345.1");
    dataset->putAndInsertString(DCM_SeriesInstanceUID, "1.2.643.2.133.3.8.1.12345.2");
    dataset->putAndInsertString(DCM_SOPInstanceUID, dcmGenerateUniqueIdentifier(uidBuffer, "1.2.643.2.133.3.8.1.12345."));
    dataset->putAndInsertString(DCM_SOPClassUID, UID_SecondaryCaptureImageStorage);
    dataset->putAndInsertString(DCM_Modality, "OT");
    dataset->putAndInsertString(DCM_ConversionType, "WSD");
}

// Шаблонная функция генерации пикселей
template<PixelType T>
std::vector<uint8_t> generate_pixel_data(const DicomConfig& config)
{
    size_t total_pixel_count = FRAME_PIXEL_COUNT * config.numberOfFrames;

    if (config.samplesPerPixel == 1)
    {
        std::vector<T> typed_pixels(total_pixel_count);

        // Базовый диапазон для 12 бит (0..4095 или -2048..2047)
        double min_val = 0;
        double max_val = (1 << config.bitsStored) - 1;
        if (config.pixelRepresentation == 1)
        {  // Signed
            min_val = -(1 << (config.bitsStored - 1));
            max_val = (1 << (config.bitsStored - 1)) - 1;
        }

        // Вычисляем величину сдвига (например, 15 - 12 + 1 = 4 бита)
        const uint16_t shift_bits = config.highBit - config.bitsStored + 1;

        auto gradient = std::views::iota(0, static_cast<int>(total_pixel_count))
            | std::views::transform(
                [&](int idx)
                {
                    int frame = idx / FRAME_PIXEL_COUNT;
                    int frame_idx = idx % FRAME_PIXEL_COUNT;
                    int r = frame_idx / COLS;
                    int c = frame_idx % COLS;

                    double factor = static_cast<double>(r + c) / static_cast<double>(ROWS + COLS - 2);
                    if (frame == 1)
                    {
                        factor = 1.0 - factor;
                    }

                    // Получаем «чистое» 12-битное значение
                    auto raw_val = static_cast<T>(min_val + factor * (max_val - min_val));

                    // Применяем побитовый сдвиг влево, если данные выровнены по левому краю
                    if (shift_bits > 0)
                    {
                        // Маскируем значение, чтобы не вылезти за 12 бит перед сдвигом
                        uint16_t mask = (1 << config.bitsStored) - 1;
                        return static_cast<T>((static_cast<uint16_t>(raw_val) & mask) << shift_bits);
                    }

                    return raw_val;
                });

        std::ranges::copy(gradient, typed_pixels.begin());
        std::span<const uint8_t> byte_view(
            reinterpret_cast<const uint8_t*>(typed_pixels.data()), typed_pixels.size() * sizeof(T));
        return std::vector<uint8_t>(byte_view.begin(), byte_view.end());
    }
    else
    {
        // Для цветных форматов (samplesPerPixel == 3)
        std::vector<uint8_t> color_pixels(total_pixel_count * 3);

        for (int f = 0; f < config.numberOfFrames; ++f)
        {
            for (int r = 0; r < ROWS; ++r)
            {
                for (int c = 0; c < COLS; ++c)
                {
                    size_t idx = (f * FRAME_PIXEL_COUNT + r * COLS + c) * 3;
                    if (config.photometricInterpretation == "RGB")
                    {
                        // Сдвигаем цветовую схему для второго фрейма
                        color_pixels[idx] = static_cast<uint8_t>((f == 0) ? (r * 255) / ROWS : (c * 255) / COLS);
                        color_pixels[idx + 1] = static_cast<uint8_t>((f == 0) ? (c * 255) / COLS : (r * 255) / ROWS);
                        color_pixels[idx + 2] = static_cast<uint8_t>(128);
                    }
                    else if (config.photometricInterpretation == "YBR_FULL")
                    {
                        color_pixels[idx] = (f == 0) ? 128 : 180;
                        color_pixels[idx + 1] = static_cast<uint8_t>((f == 0) ? (r * 255) / ROWS : (c * 255) / ROWS);
                        color_pixels[idx + 2] = static_cast<uint8_t>((f == 0) ? (c * 255) / COLS : (r * 255) / ROWS);
                    }
                }
            }
        }
        return color_pixels;
    }
}

// Добавление LUT-таблиц для PALETTE COLOR
void setup_palette_lut(DcmDataset* dataset)
{
    uint16_t lutDescriptor[] = { 256, 0, 16 };
    dataset->putAndInsertUint16Array(DCM_RedPaletteColorLookupTableDescriptor, lutDescriptor, 3);
    dataset->putAndInsertUint16Array(DCM_GreenPaletteColorLookupTableDescriptor, lutDescriptor, 3);
    dataset->putAndInsertUint16Array(DCM_BluePaletteColorLookupTableDescriptor, lutDescriptor, 3);

    std::vector<uint16_t> red_lut(256), green_lut(256), blue_lut(256);
    for (int i = 0; i < 256; ++i)
    {
        red_lut[i] = static_cast<uint16_t>(i * 257);
        green_lut[i] = static_cast<uint16_t>((255 - i) * 257);
        blue_lut[i] = static_cast<uint16_t>(128 * 257);
    }

    dataset->putAndInsertUint16Array(DCM_RedPaletteColorLookupTableData, red_lut.data(), 256);
    dataset->putAndInsertUint16Array(DCM_GreenPaletteColorLookupTableData, green_lut.data(), 256);
    dataset->putAndInsertUint16Array(DCM_BluePaletteColorLookupTableData, blue_lut.data(), 256);
}

// Основная функция сборки DICOM файла
void create_dicom_file(const DicomConfig& config)
{
    DcmFileFormat fileformat;
    DcmDataset* dataset = fileformat.getDataset();

    populate_basic_tags(dataset);

    // Image Pixel Module Tags
    dataset->putAndInsertUint16(DCM_Rows, ROWS);
    dataset->putAndInsertUint16(DCM_Columns, COLS);
    dataset->putAndInsertString(DCM_PhotometricInterpretation, config.photometricInterpretation.c_str());
    dataset->putAndInsertUint16(DCM_BitsAllocated, config.bitsAllocated);
    dataset->putAndInsertUint16(DCM_BitsStored, config.bitsStored);
    dataset->putAndInsertUint16(DCM_HighBit, config.highBit);
    dataset->putAndInsertUint16(DCM_PixelRepresentation, config.pixelRepresentation);
    dataset->putAndInsertUint16(DCM_SamplesPerPixel, config.samplesPerPixel);

    if (config.samplesPerPixel > 1)
    {
        dataset->putAndInsertUint16(DCM_PlanarConfiguration, config.planarConfiguration);
    }

    // Логика поддержки Multi-frame (тег количества фреймов всегда пишется строкой VR=IS)
    if (config.numberOfFrames > 1)
    {
        dataset->putAndInsertString(DCM_NumberOfFrames, std::to_string(config.numberOfFrames).c_str());
        // Frame Increment Pointer указывает вьюверу, как переключать кадры (поставим базовый тег FrameTime)
        dataset->putAndInsertString(DCM_FrameIncrementPointer, "00181063");
        dataset->putAndInsertString(DCM_FrameTime, "500");  // 500 мс на кадр при проигрывании кино-петли
    }

    if (config.photometricInterpretation == "PALETTE COLOR")
    {
        setup_palette_lut(dataset);
    }

    // Генерация пикселей (общий размер автоматически масштабируется под количество фреймов)
    std::vector<uint8_t> raw_pixels;
    if (config.bitsAllocated == 8)
    {
        if (config.pixelRepresentation == 1)
            raw_pixels = generate_pixel_data<int8_t>(config);
        else
            raw_pixels = generate_pixel_data<uint8_t>(config);
    }
    else
    {
        if (config.pixelRepresentation == 1)
            raw_pixels = generate_pixel_data<int16_t>(config);
        else
            raw_pixels = generate_pixel_data<uint16_t>(config);
    }

    // Запись PixelData элемента
    if (config.bitsAllocated == 8)
    {
        dataset->putAndInsertUint8Array(DCM_PixelData, raw_pixels.data(), raw_pixels.size());
    }
    else
    {
        dataset->putAndInsertUint16Array(
            DCM_PixelData, reinterpret_cast<const uint16_t*>(raw_pixels.data()), raw_pixels.size() / 2);
    }

    OFCondition status = fileformat.saveFile(config.filename.c_str(), EXS_LittleEndianExplicit);

    if (status.good())
    {
        std::cout << "[SUCCESS] Сгенерирован файл (" << config.numberOfFrames << " фр.): " << config.filename << "\n";
    }
    else
    {
        std::cerr << "[ERROR] Ошибка записи файла " << config.filename << ": " << status.text() << "\n";
    }
}

int main()
{
    // Вектор конфигураций, теперь включающий как однокадровые, так и двухкадровые файлы
    const std::vector<DicomConfig> target_files = { // MONOCHROME2 (со знаками и без, 1 и 2 фрейма)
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

    std::cout << "Запуск генерации тестовых файлов с поддержкой Multi-frame (C++20 & DCMTK 3.7.0)...\n";

    for (const auto& config : target_files)
    {
        create_dicom_file(config);
    }

    return 0;
}
