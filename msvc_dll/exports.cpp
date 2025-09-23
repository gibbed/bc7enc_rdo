#include "../rdo_bc_encoder.h"

extern "C" void __declspec(dllexport) clear_params(rdo_bc::rdo_bc_params &rp)
{
    rp = {};
    rp.clear();
}

enum class EncodeResult
{
    Success = 0,
    InitFailed,
    EncodeFailed,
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

    const uint32_t total_size = encoder.get_total_blocks_all_mips_size_in_bytes();
    if(output_size < total_size)
    {
        return EncodeResult::OutputInsufficientSize;
    }

    output_width      = encoder.get_orig_width();
    output_height     = encoder.get_orig_height();
    output_mip_levels = encoder.get_mip_levels();
    output_has_alpha  = encoder.get_has_alpha();
    std::memcpy(output_data, encoder.get_blocks(), total_size);
    output_size = total_size;
    return EncodeResult::Success;
}
