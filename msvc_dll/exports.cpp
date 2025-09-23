#include "../rdo_bc_encoder.h"

extern "C" void __declspec(dllexport) clear_params(rdo_bc::rdo_bc_params &rp)
{
    rp = {};
    rp.clear();
}

extern "C" int32_t __declspec(dllexport) get_mip_levels(uint32_t width, uint32_t height)
{
    // lifted from image_u8_mip::generate_mipmaps
    int levels = 1 + ilogb(std::max(width, height));
    return levels;
}

extern "C" bool __declspec(dllexport) get_total_blocks_all_mips(uint32_t width, uint32_t height, uint32_t mip_levels,
                                                                DXGI_FORMAT dxgi_format,
                                                                uint32_t   &total_blocks_all_mips)
{
    // lifted from rdo_bc_encoder::init_source_image
    uint32_t pixel_format_bpp;
    switch(dxgi_format)
    {
    case DXGI_FORMAT_BC1_UNORM:
    case DXGI_FORMAT_BC4_UNORM: pixel_format_bpp = 4; break;
    case DXGI_FORMAT_BC3_UNORM:
    case DXGI_FORMAT_BC5_UNORM:
    case DXGI_FORMAT_BC7_UNORM: pixel_format_bpp = 8; break;
    default: return false;
    }

    uint32_t bytes_per_block = (16 * pixel_format_bpp) / 8;

    // from utils::save_dds
    uint32_t mipWidth     = width;
    uint32_t mipHeight    = height;
    total_blocks_all_mips = 0;
    for(size_t i = 0; i < mip_levels; i++)
    {
        // pixel_format_bpp * 2 = bytes per pixel
        uint32_t bytes =
            std::max(1u, ((mipWidth + 3) / 4)) * std::max(1u, ((mipHeight + 3) / 4)) * pixel_format_bpp * 2;
        total_blocks_all_mips += bytes;

        mipWidth /= 2;
        mipHeight /= 2;
    }
    return true;
}

enum class EncodeResult : uint32_t
{
    Success = 0,
    InitFailed,
    EncodeFailed,
    GetTotalBlocksAllMipsFailed,
    TotalBlocksAllMipsMismatch,
    OutputInsufficientSize,
};

extern "C" EncodeResult __declspec(dllexport) encode(rdo_bc::rdo_bc_params &rp, uint32_t input_width,
                                                     uint32_t input_height, const void *input_rgba,
                                                     uint32_t &output_width, uint32_t &output_height,
                                                     uint32_t &output_mip_levels, bool &output_has_alpha,
                                                     void *output_data, uint32_t &output_size)
{
    utils::image_u8 input_image;
    input_image.init(input_width, input_height);
    std::memcpy(&input_image.get_pixels()[0], input_rgba, sizeof(uint32_t) * input_width * input_height);

    rdo_bc::rdo_bc_encoder encoder;
    if(!encoder.init(input_image, rp))
    {
        return EncodeResult::InitFailed;
    }

    if(!encoder.encode())
    {
        return EncodeResult::EncodeFailed;
    }

    output_width      = encoder.get_orig_width();
    output_height     = encoder.get_orig_height();
    output_mip_levels = encoder.get_mip_levels();
    output_has_alpha  = encoder.get_has_alpha();

    uint32_t total_size;
    if(!get_total_blocks_all_mips(output_width, output_height, output_mip_levels, rp.m_dxgi_format, total_size))
    {
        return EncodeResult::GetTotalBlocksAllMipsFailed;
    }

    if(encoder.get_total_blocks_all_mips_size_in_bytes() < total_size)
    {
        return EncodeResult::TotalBlocksAllMipsMismatch;
    }

    if(output_size < total_size)
    {
        return EncodeResult::OutputInsufficientSize;
    }

    std::memcpy(output_data, encoder.get_blocks(), total_size);
    output_size = total_size;
    return EncodeResult::Success;
}
