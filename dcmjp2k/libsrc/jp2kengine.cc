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
#include "dcmtk/ofstd/ofconsol.h"
#include "dcmtk/dcmdata/dcerror.h"
#include "dcmtk/dcmimgle/diutils.h"
#include "dcmtk/dcmjp2k/dj2kutil.h"

// dcmimgle includes
#include "dcmtk/dcmimgle/dcmimage.h" /* for class DicomImage */

#include "dcmtk/dcmjp2k/invocable.h" /* for somi::scope_guard */

#include <math.h>
#include <grok.h>

#include "jp2kengine.h"

#include <concepts>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <algorithm>
#include <atomic>

namespace somi
{

std::atomic<int> init_reference_count{ 0 };

void jp2kInitialize()
{
    int previous_count = init_reference_count.fetch_add(1);

    if (previous_count == 0)
    {
        uint8_t numThreads = 4;
        grk_initialize(nullptr, numThreads, nullptr);
    }
}

// освобождение ресурсов JPEG-2000 кодека
void jp2kDeInitialize()
{
    int previous_count = init_reference_count.fetch_sub(1);
    if (previous_count == 1)
    {
        grk_deinitialize();
    }
    else if (previous_count <= 0)
    {
        init_reference_count.store(0);
    }
}

static size_t code_istream_read(uint8_t* buffer, size_t numBytes, void* user_data)
{
    std::istream* strm = static_cast<std::istream*>(user_data);
    if (strm == nullptr)
        return 0;
    try
    {
        strm->read(reinterpret_cast<char*>(buffer), numBytes);
        if (strm->bad())
            return 0;
    }
    catch (const std::exception&)
    {
        return 0;
    }
    return strm->gcount();
}

static bool code_istream_seek(uint64_t offset, void* user_data)
{
    std::istream* strm = static_cast<std::istream*>(user_data);
    if (strm == nullptr)
        return false;
    if (offset > static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max()))
        return false;
    try
    {
        strm->seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (strm->bad())
            return false;
    }
    catch (const std::exception&)
    {
        return false;
    }
    return true;
}

static size_t code_ostream_write(const uint8_t* buffer, size_t numBytes, void* user_data)
{
    std::ostream* strm = static_cast<std::ostream*>(user_data);
    if (strm == nullptr)
        return 0;
    try
    {
        strm->write(reinterpret_cast<const char*>(buffer), numBytes);
        if (strm->bad())
            return 0;
    }
    catch (const std::exception&)
    {
        return 0;
    }
    return numBytes;
}

static bool code_ostream_seek(uint64_t offset, void* user_data)
{
    std::ostream* strm = static_cast<std::ostream*>(user_data);
    if (strm == nullptr)
        return false;
    if (offset > static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max()))
        return false;
    try
    {
        strm->seekp(static_cast<std::streamoff>(offset), std::ios::beg);
        if (strm->bad())
            return false;
    }
    catch (const std::exception&)
    {
        return false;
    }
    return true;
}

template<typename T>
concept ValidIntegerOutput = std::integral<T> && (sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4);

/**
 * @brief заполнение компонента gtk_image из входного буфера
 */
template<typename I, ValidIntegerOutput O>
void fill_grk_component(grk_image_comp& comp, std::span<const I> inpData, size_t inpStride)
{
    if (comp.data == nullptr)
    {
        throw std::invalid_argument("Empty component data buffer");
    }

    size_t width = comp.w;
    size_t height = comp.h;
    size_t stride = comp.stride;

    const size_t requiredSize = width * height;
    if (inpData.size() < requiredSize)
    {
        throw std::out_of_range("Input plane data buffer is too small.");
    }

    O* dstBase = reinterpret_cast<O*>(comp.data);

    for (size_t y = 0; y < height; ++y)
    {
        const I* rowSrc = inpData.data() + y * width * inpStride;
        O* rowDst = dstBase + static_cast<size_t>(y) * stride;

        for (size_t x = 0; x < width; ++x)
        {
            rowDst[x] = static_cast<O>(*rowSrc);
            rowSrc += inpStride;
        }
    }
}

/**
 * Настройка irreversible JPEG-2000 сжатия для DICOM
 * @param parameters Структура параметров Grok
 * @param quality Нормализованное качество от 0.0 (минимум) до 1.0 (максимум)
 */
void configure_grok_dicom_quality(grk_cparameters& parameters, double quality)
{
    // 1. Безопасное ограничение диапазона [0.0; 1.0]
    quality = std::max(0.0, std::min(1.0, quality));

    // 2. Включаем irreversible-кодирование (Вейвлет 9/7, как требует DICOM Lossy Transfer Syntax)
    parameters.irreversible = 1;
    parameters.numlayers = 1;

    // 3. Задаем медицинские границы коэффициентов сжатия
    // 1.0f  - это 1:1 (исходный объем данных, максимальное качество)
    // 25.0f - это 25:1 (сжатие в 25 раз, нижний предел для большинства модальностей)
    double max_compression_ratio = 25.0;
    double min_compression_ratio = 1.0;

    // 4. Экспоненциальное распределение уровня качества (нелинейное)
    // Это важно: радиологом нужен больший контроль на высоких значениях качества (от 1:1 до 5:1),
    // чем в зоне сильной деградации (от 15:1 до 25:1).
    // Формула инвертирует шкалу: quality=1.0 -> ratio=1.0; quality=0.0 -> ratio=25.0
    double target_ratio = min_compression_ratio * std::pow(max_compression_ratio / min_compression_ratio, 1.0 - quality);

    // 5. Передаем кодек-параметр
    parameters.layer_rate[0] = target_ratio;
    parameters.allocation_by_rate_distortion = true;  // Кодировать, ориентируясь на layer_rate
    parameters.allocation_by_quality = false;         // Отключаем кодирование по PSNR values
}

// компрессия данных картинки в JPEG-2000
OFCondition jp2kEncodeBuffer(unsigned int width,
    unsigned int height,
    uint8_t bitsAllocated,
    uint8_t bitsStored,
    bool sgnd,
    EP_Interpretation colorModel,
    const std::vector<std::span<const std::byte>>& comps,
    size_t compShift,
    J2K_CodecType codecType,
    J2K_Progression progressionOrder,
    bool losslessProcess,
    double compressionRatio,
    J2K_OutputFormat fmt,
    std::ostream& output)
{
    uint8_t bytesPerSample = bitsAllocated / 8;
    if ((bytesPerSample != 1 && bytesPerSample != 2 && bytesPerSample != 4) || comps.empty())
        return EC_J2KUnsupportedBitDepth;

    // поддерживаем RGB, YBR_FULL, MONOCHROME1/2 и PALETTE_COLOR (только lossless)
    if (colorModel != EPI_Monochrome1 && colorModel != EPI_Monochrome2 && colorModel != EPI_YBR_Full && colorModel != EPI_RGB
        && colorModel != EPI_PaletteColor)
        return EC_J2KUnsupportedColorTransform;

    if (colorModel == EPI_PaletteColor && !losslessProcess)
        return EC_J2KUnsupportedColorTransform;

    size_t numComps = comps.size();

    // выбираем параметры цветового пространства
    GRK_COLOR_SPACE colourSpace = GRK_CLRSPC_GRAY;
    if (colorModel == EPI_YBR_Full)
    {
        colourSpace = GRK_CLRSPC_SYCC;
    }
    else if (numComps >= 3)
    {
        colourSpace = GRK_CLRSPC_SRGB;
    }

    // initialize compress parameters
    grk_cparameters compressParams;
    grk_compress_set_default_params(&compressParams);

    // используем MTC для всех типов много-компонентных кроме YCC и монохромных
    if (numComps >= 3 && colourSpace != GRK_CLRSPC_GRAY && colourSpace != GRK_CLRSPC_SYCC)
    {
        compressParams.mct = 1;
    }

    switch (fmt)
    {
        case EJ2O_format_j2k:
            compressParams.cod_format = GRK_FMT_J2K;
            break;
        case EJ2O_format_jp2:
            compressParams.cod_format = GRK_FMT_JP2;
            break;
    }

    if (codecType == EJ2CT_htj2k)
    {
        compressParams.cblk_sty = GRK_CBLKSTY_HT_ONLY;
        compressParams.numgbits = 1;
        compressParams.rsiz |= GRK_JPH_RSIZ_FLAG;
    }

    // Enable irreversible (lossy) or reversible (lossless) compression
    if (!losslessProcess)
    {
        configure_grok_dicom_quality(compressParams, compressionRatio);
    }
    else
    {
        // compressParams.layer_rate[0] = 0;
        // compressParams.numlayers = 1;
        // compressParams.allocation_by_rate_distortion = false;
    }
    // используем только один текущий исполнитель
    compressParams.num_threads = 1;

    switch (progressionOrder)
    {
        case EJ2O_progression_auto:
            compressParams.prog_order = GRK_LRCP;
            break;
        case EJ2O_progression_lrcp:
            compressParams.prog_order = GRK_LRCP;
            break;
        case EJ2O_progression_rlcp:
            compressParams.prog_order = GRK_RLCP;
            break;
        case EJ2O_progression_rpcl:
            compressParams.prog_order = GRK_RPCL;
            break;
        case EJ2O_progression_pcrl:
            compressParams.prog_order = GRK_PCRL;
            break;
        case EJ2O_progression_cprl:
            compressParams.prog_order = GRK_CPRL;
            break;
    }

    const grk_data_type input_data_type
        = grk_compress_get_recommended_data_type(&compressParams, bitsStored, compressParams.mct);

    // create image that will be passed to encoder
    const auto components = std::make_unique<grk_image_comp[]>(numComps);
    for (uint32_t i = 0; i < numComps; ++i)
    {
        auto c = &components[i];
        c->w = width;
        c->h = height;
        c->dx = 1;
        c->dy = 1;
        c->prec = bitsStored;
        c->sgnd = sgnd;
        c->data_type = input_data_type;
    }

    auto encInputImage = grk_image_new(numComps, components.get(), colourSpace, true);
    if (!encInputImage)
        return EC_J2KCodecInvalidParameters;

    somi::scope_guard encInputImage_guard(
        [&encInputImage]()
        {
            if (encInputImage != nullptr)
                grk_object_unref(&encInputImage->obj);
        });

    // fill in component data
    try
    {
        for (uint16_t c = 0; c < numComps; ++c)
        {
            auto& comp = encInputImage->comps[c];
            if (input_data_type == GRK_INT_32)
            {
                if (bytesPerSample == 1)
                {
                    if (sgnd)
                        fill_grk_component<int8_t, int32_t>(comp,
                            std::span<const int8_t>(reinterpret_cast<const int8_t*>(comps[c].data()), comps[c].size()),
                            compShift);
                    else
                        fill_grk_component<uint8_t, int32_t>(comp,
                            std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(comps[c].data()), comps[c].size()),
                            compShift);
                }
                else if (bytesPerSample == 2)
                {
                    if (sgnd)
                        fill_grk_component<int16_t, int32_t>(comp,
                            std::span<const int16_t>(reinterpret_cast<const int16_t*>(comps[c].data()), comps[c].size() / 2),
                            compShift);
                    else
                        fill_grk_component<uint16_t, int32_t>(comp,
                            std::span<const uint16_t>(reinterpret_cast<const uint16_t*>(comps[c].data()), comps[c].size() / 2),
                            compShift);
                }
                else
                {
                    if (sgnd)
                        fill_grk_component<int32_t, int32_t>(comp,
                            std::span<const int32_t>(reinterpret_cast<const int32_t*>(comps[c].data()), comps[c].size() / 4),
                            compShift);
                    else
                        fill_grk_component<uint32_t, int32_t>(comp,
                            std::span<const uint32_t>(reinterpret_cast<const uint32_t*>(comps[c].data()), comps[c].size() / 4),
                            compShift);
                }
            }
            else
            {
                if (bytesPerSample == 1)
                {
                    if (sgnd)
                        fill_grk_component<int8_t, int16_t>(comp,
                            std::span<const int8_t>(reinterpret_cast<const int8_t*>(comps[c].data()), comps[c].size()),
                            compShift);
                    else
                        fill_grk_component<uint8_t, int16_t>(comp,
                            std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(comps[c].data()), comps[c].size()),
                            compShift);
                }
                else if (bytesPerSample == 2)
                {
                    if (sgnd)
                        fill_grk_component<int16_t, int16_t>(comp,
                            std::span<const int16_t>(reinterpret_cast<const int16_t*>(comps[c].data()), comps[c].size() / 2),
                            compShift);
                    else
                        fill_grk_component<uint16_t, int16_t>(comp,
                            std::span<const uint16_t>(reinterpret_cast<const uint16_t*>(comps[c].data()), comps[c].size() / 2),
                            compShift);
                }
            }
        }
    }
    catch (const std::exception&)
    {
        return EC_J2KCodecUnsupportedValue;
    }


    grk_stream_params outputStreamParams = {};

    outputStreamParams.write_fn = code_ostream_write;
    outputStreamParams.seek_fn = code_ostream_seek;
    outputStreamParams.user_data = static_cast<void*>(&output);

    // initialize compressor
    grk_object* codec = grk_compress_init(&outputStreamParams, &compressParams, encInputImage);
    if (!codec)
        return EC_J2KCodecInvalidParameters;

    somi::scope_guard codec_guard(
        [&codec]()
        {
            if (codec != nullptr)
                grk_object_unref(codec);
        });

    // compress
    uint64_t compressedLength = grk_compress(codec, nullptr);
    if (compressedLength == 0)
        return EC_J2KCodecUnsupportedValue;

    return EC_Normal;
}


/**
 * @brief объединения компонентов gtk_image в результирующий буфер
 */
template<typename I, ValidIntegerOutput O>
void merge_grk_components(const grk_image* image, std::span<O> outBuffer, uint32_t outW, uint32_t outH, DataLayout layout)
{
    if (!image || !image->comps || (image->numcomps != 1 && image->numcomps != 2 && image->numcomps != 3))
    {
        throw std::invalid_argument("Grok image must have exactly 1, 2 or 3 components.");
    }

    const uint32_t numComps = image->numcomps;
    const size_t planeSize = static_cast<size_t>(outW) * outH;

    const size_t requiredSize = planeSize * numComps;
    if (outBuffer.size() < requiredSize)
    {
        throw std::out_of_range("Output buffer is too small.");
    }

    bool fillRequired = false;
    for (uint32_t c = 0; c < numComps; ++c)
    {
        const auto& comp = image->comps[c];
        if (comp.w != outW || comp.h != outH)
        {
            fillRequired = true;
            break;
        }
    }

    // Инициализация нулями (для пустот в неполных компонентах)
    if (fillRequired)
    {
        std::fill(outBuffer.begin(), outBuffer.end(), O{ 0 });
    }

    // Шаг записи результирующего элемента: для Planar плоскости идут подряд,
    // для Interleaved компоненты чередуются внутри пикселя.
    const size_t dstStep = (layout == DataLayout::Planar) ? 1 : numComps;

    // Когда I и O совпадают по размеру, приведение типов тождественно,
    // и строки можно копировать поблочно через memcpy вместо поэлементного цикла.
    constexpr bool identityCast = sizeof(I) == sizeof(O);

    for (uint32_t c = 0; c < numComps; ++c)
    {
        const auto& comp = image->comps[c];
        const I* srcBase = reinterpret_cast<const I*>(comp.data);
        if (!srcBase)
            continue;

        // База назначения для компонента с учётом смещения x0/y0 внутри кадра.
        const size_t destBase = (layout == DataLayout::Planar)
            ? static_cast<size_t>(c) * planeSize + comp.x0 + static_cast<size_t>(comp.y0) * outW
            : static_cast<size_t>(c) + (comp.x0 + static_cast<size_t>(comp.y0) * outW) * numComps;

        for (uint32_t y = 0; y < comp.h; ++y)
        {
            const I* rowSrc = srcBase + static_cast<size_t>(y) * comp.stride;
            O* rowDst
                = outBuffer.data() + destBase + static_cast<size_t>(y) * outW * ((layout == DataLayout::Planar) ? 1 : numComps);

            if constexpr (identityCast)
            {
                if (layout == DataLayout::Planar)
                {
                    // Полностью непрерывная строка — копируем одним блоком.
                    std::memcpy(rowDst, rowSrc, static_cast<size_t>(comp.w) * sizeof(I));
                    continue;
                }
            }

            // Interleaved либо ненулевой сдвиг разрядности — поэлементно.
            O* dst = rowDst;
            for (uint32_t x = 0; x < comp.w; ++x)
            {
                *dst = static_cast<O>(rowSrc[x]);
                dst += dstStep;
            }
        }
    }
}

OFCondition jp2kDecodeBuffer(std::istream& code_stream,
    EP_Interpretation colorModel,
    unsigned int bytesPerSample,
    DataLayout dataLayout,
    const std::function<OFCondition(EP_Interpretation out_colorModel,
        unsigned int out_width,
        unsigned int out_height,
        unsigned int out_num_comps,
        unsigned int out_prec,
        bool out_sgnd,
        std::span<std::byte>& outBuffer)>& fnOutput)
{
    if (fnOutput == nullptr)
        return EC_IllegalCall;

    if (bytesPerSample < 1 || bytesPerSample > 2)
        return EC_J2KCodecInvalidParameters;

    // compressed image header info
    grk_header_info headerInfo = {};

    grk_stream_params decCompressedStream = {};
    decCompressedStream.read_fn = code_istream_read;
    decCompressedStream.seek_fn = code_istream_seek;
    decCompressedStream.user_data = static_cast<void*>(&code_stream);
    code_stream.seekg(0, std::ios::end);
    auto end_pos = code_stream.tellg();
    decCompressedStream.stream_len = end_pos;
    code_stream.seekg(0, std::ios::beg);

    grk_decompress_parameters decompressParams = {};

    grk_object* codec = grk_decompress_init(&decCompressedStream, &decompressParams);
    if (!codec)
    {
        return EC_J2KInvalidCompressedData;
    }

    somi::scope_guard codec_guard(
        [&codec]()
        {
            if (codec != nullptr)
                grk_object_unref(codec);
        });

    if (!grk_decompress_read_header(codec, &headerInfo))
    {
        return EC_J2KInvalidCompressedData;
    }

    uint16_t numComps = headerInfo.header_image.numcomps;
    uint32_t width = headerInfo.header_image.comps[0].w;
    uint32_t height = headerInfo.header_image.comps[0].h;
    uint8_t prec = headerInfo.header_image.comps[0].prec;
    bool sgnd = headerInfo.header_image.comps[0].sgnd;

    // вычисляем итоговый размер изображения и знаковость данных
    for (auto c = 1; c < numComps; ++c)
    {
        width = std::max(width, headerInfo.header_image.comps[c].w);
        height = std::max(height, headerInfo.header_image.comps[c].h);
        prec = std::max(prec, headerInfo.header_image.comps[c].prec);

        // не допускаем различия в знаковости данных компонентов
        if (sgnd != headerInfo.header_image.comps[c].sgnd)
            return EC_J2KImageDataMismatch;
    }

    // данные компонент влезают в заказанный размер данных?
    if (prec > bytesPerSample * 8)
        return EC_J2KImageDataMismatch;

    EP_Interpretation outpColorModel;

    // сверяем данные заголовка потока с тем что указано в полях DICOM
    switch (colorModel)
    {
        case EPI_Monochrome1:
        case EPI_Monochrome2:
            // это модели должны содержать только 1 канал
            if (numComps != 1)
                return EC_J2KUnsupportedImageType;
            outpColorModel = colorModel;
            break;
        case EPI_PaletteColor:
            if (numComps == 1)
            {
                outpColorModel = colorModel;
            }
            else if (numComps == 3)
            {
                // допускаем такое несовпадение
                outpColorModel = headerInfo.mct ? EPI_RGB : EPI_YBR_Full;
            }
            else
                return EC_J2KUnsupportedImageType;
            break;
        case EPI_RGB:
            // проверять headerInfo.mct ?
            if (numComps != 3)
                return EC_J2KUnsupportedImageType;
            outpColorModel = EPI_RGB;
            break;
        case EPI_ARGB:
            if (numComps != 4)
                return EC_J2KUnsupportedImageType;
            outpColorModel = EPI_ARGB;
            break;
        case EPI_CMYK:
            if (numComps != 4)
                return EC_J2KUnsupportedImageType;
            outpColorModel = EPI_CMYK;
            break;
        case EPI_YBR_Full:
            if (numComps != 3)
                return EC_J2KUnsupportedImageType;
            outpColorModel = EPI_YBR_Full;
            break;
        case EPI_YBR_RCT:
            // поток irreversible качества а исходная модель указывает на reversible
            if (headerInfo.irreversible)
                return EC_J2KUnsupportedImageType;
            if (numComps != 3)
                return EC_J2KUnsupportedImageType;
            outpColorModel = headerInfo.mct ? EPI_RGB : EPI_YBR_Full;
            break;
        case EPI_YBR_ICT:
            if (numComps != 3)
                return EC_J2KUnsupportedImageType;
            outpColorModel = headerInfo.mct ? EPI_RGB : EPI_YBR_Full;
            break;
        case EPI_YBR_Full_422:
        case EPI_YBR_Partial_422:
            // скорее всего ошибка предыдущего кодировщика
            if (numComps != 3)
                return EC_J2KUnsupportedImageType;
            // надо бы еще проверить dx/dy второй и третьей компоненты ?
            outpColorModel = headerInfo.mct ? EPI_RGB : EPI_YBR_Full;
            break;
        default:
            // пока считаем это ошибкой, в теории можно привести к RGB/Monochrome
            return EC_J2KUnsupportedImageType;
    }

    std::span<std::byte> outBuffer;
    OFCondition cond = fnOutput(outpColorModel, width, height, numComps, prec, sgnd, outBuffer);
    if (cond.bad())
        return cond;

    if (outBuffer.data() == nullptr || outBuffer.empty())
        return EC_IllegalCall;

    bool rc = grk_decompress(codec, nullptr);
    if (!rc)
        return EC_J2KInvalidCompressedData;

    grk_image* image = grk_decompress_get_image(codec);
    if (image == nullptr)
        return EC_InternalError;

    uint64_t data_size = numComps * width * height;
    try
    {
        switch (image->comps[0].data_type)
        {
            case GRK_INT_16:
            {
                if (bytesPerSample == 1)
                    merge_grk_components<int16_t, Uint8>(image,
                        std::span<Uint8>(reinterpret_cast<Uint8*>(outBuffer.data()), data_size),
                        width,
                        height,
                        dataLayout);
                else
                    merge_grk_components<int16_t, Uint16>(image,
                        std::span<Uint16>(reinterpret_cast<Uint16*>(outBuffer.data()), data_size),
                        width,
                        height,
                        dataLayout);
            }
            break;
            case GRK_INT_32:
            {
                if (bytesPerSample == 1)
                    merge_grk_components<int32_t, Uint8>(image,
                        std::span<Uint8>(reinterpret_cast<Uint8*>(outBuffer.data()), data_size),
                        width,
                        height,
                        dataLayout);
                else
                    merge_grk_components<int32_t, Uint16>(image,
                        std::span<Uint16>(reinterpret_cast<Uint16*>(outBuffer.data()), data_size),
                        width,
                        height,
                        dataLayout);
            }
            break;
            default:
                return EC_J2KCodecUnsupportedValue;
                break;
        }
    }
    catch (const std::exception&)
    {
        return EC_J2KCodecUnsupportedValue;
    }

    return EC_Normal;
}

OFCondition jp2kHeaderInfo(std::istream& code_stream,
    unsigned int& width,
    unsigned int& height,
    unsigned int& num_components,
    unsigned int& prec,
    bool& sgnd)
{
    // compressed image header info
    grk_header_info headerInfo = {};

    grk_stream_params decCompressedStream = {};
    decCompressedStream.read_fn = code_istream_read;
    decCompressedStream.seek_fn = code_istream_seek;
    decCompressedStream.user_data = static_cast<void*>(&code_stream);
    code_stream.seekg(0, std::ios::end);
    auto end_pos = code_stream.tellg();
    decCompressedStream.stream_len = end_pos;
    code_stream.seekg(0, std::ios::beg);

    grk_decompress_parameters decompressParams = {};

    grk_object* codec = grk_decompress_init(&decCompressedStream, &decompressParams);
    if (!codec)
    {
        return EC_J2KInvalidCompressedData;
    }

    somi::scope_guard codec_guard(
        [&codec]()
        {
            if (codec != nullptr)
                grk_object_unref(codec);
        });

    if (!grk_decompress_read_header(codec, &headerInfo))
    {
        return EC_J2KInvalidCompressedData;
    }

    num_components = headerInfo.header_image.numcomps;
    width = headerInfo.header_image.comps[0].w;
    height = headerInfo.header_image.comps[0].h;
    prec = headerInfo.header_image.comps[0].prec;
    sgnd = headerInfo.header_image.comps[0].sgnd;

    return EC_Normal;
}

std::string jp2kLibraryVersionString()
{
    return (std::string) "JPEG-2000 Grok version " + grk_version();
}

}  // namespace somi
