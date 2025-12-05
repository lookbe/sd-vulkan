#include "stable-diffusion.h"
#include "stb_image_write.h"
#include <math.h>
#include <cstdlib>
#include <vector>
#include <string>

int main() {
  sd_ctx_params_t sd_ctx_params;
  sd_ctx_params.model_path = "C:\\Users\\PC\\Downloads\\SSD-1B_fp8_e4m3fn.safetensors";
  sd_ctx_params.clip_l_path = "";
  sd_ctx_params.clip_g_path = "";
  sd_ctx_params.clip_vision_path = "";
  sd_ctx_params.t5xxl_path = "";
  sd_ctx_params.llm_path = "";
  sd_ctx_params.llm_vision_path = "";
  sd_ctx_params.diffusion_model_path = "";
  sd_ctx_params.high_noise_diffusion_model_path = "";
  sd_ctx_params.vae_path = "";
  sd_ctx_params.taesd_path = "";
  sd_ctx_params.control_net_path = "";
  sd_ctx_params.lora_model_dir = "";
  sd_ctx_params.embedding_dir = "";
  sd_ctx_params.photo_maker_path = "";
  sd_ctx_params.tensor_type_rules = "";
  sd_ctx_params.vae_decode_only = true;
  sd_ctx_params.free_params_immediately = true;
  sd_ctx_params.n_threads = 16;
  sd_ctx_params.wtype = SD_TYPE_COUNT;
  sd_ctx_params.rng_type = CUDA_RNG;
  sd_ctx_params.sampler_rng_type = RNG_TYPE_COUNT;
  sd_ctx_params.prediction = DEFAULT_PRED;
  sd_ctx_params.lora_apply_mode = LORA_APPLY_AUTO;
  sd_ctx_params.offload_params_to_cpu = false;
  sd_ctx_params.keep_clip_on_cpu = false;
  sd_ctx_params.keep_control_net_on_cpu = false;
  sd_ctx_params.keep_vae_on_cpu = false;
  sd_ctx_params.diffusion_flash_attn = false;
  sd_ctx_params.tae_preview_only = false;
  sd_ctx_params.diffusion_conv_direct = false;
  sd_ctx_params.vae_conv_direct = false;
  sd_ctx_params.force_sdxl_vae_conv_scale = false;
  sd_ctx_params.chroma_use_dit_mask = true;
  sd_ctx_params.chroma_use_t5_mask = false;
  sd_ctx_params.chroma_t5_mask_pad = 1;
  sd_ctx_params.flow_shift = INFINITY;

  int width = 512, height = 512;
  int batch_count = 1;

  sd_image_t init_image;
  memset(&init_image, 0, sizeof(init_image));

  sd_image_t control_image;
  memset(&control_image, 0, sizeof(control_image));

  sd_image_t mask_image;
  memset(&mask_image, 0, sizeof(mask_image));

  sd_sample_params_t sample_params;
  sd_sample_params_init(&sample_params);

  sd_pm_params_t pm_params;
  memset(&pm_params, 0, sizeof(pm_params));

  sd_tiling_params_t vae_tiling_params = {false, 0, 0, 0.5f, 0.0f, 0.0f};

  sd_easycache_params_t easycache_params;
  sd_easycache_params_init(&easycache_params);

  sd_img_gen_params_t img_gen_params;
  img_gen_params.prompt = "realistic house viewed from the outside, game background, soft muted colors, intricate details, lush foliage, peaceful atmosphere, concept art, artistic, detailed, high resolution";
  img_gen_params.negative_prompt = "";
  img_gen_params.clip_skip = -1;
  img_gen_params.init_image = init_image;
  img_gen_params.ref_images = nullptr;
  img_gen_params.ref_images_count = 0;
  img_gen_params.auto_resize_ref_image = true;
  img_gen_params.increase_ref_index = false;
  img_gen_params.mask_image = mask_image;
  img_gen_params.width = width;
  img_gen_params.height = height;
  img_gen_params.sample_params = sample_params;
  img_gen_params.strength = 0.75;
  img_gen_params.seed = 42;
  img_gen_params.batch_count = batch_count;
  img_gen_params.control_image = control_image;
  img_gen_params.control_strength = 0.9;
  img_gen_params.pm_params = pm_params;
  img_gen_params.vae_tiling_params = vae_tiling_params;
  img_gen_params.easycache = easycache_params;

  sd_image_t *results = nullptr;
  int num_results = 0;

  sd_ctx_t *sd_ctx = new_sd_ctx(&sd_ctx_params);
  if (sd_ctx == nullptr) {
    return 1;
  }

  results = generate_image(sd_ctx, &img_gen_params);
  num_results = batch_count;
  free_sd_ctx(sd_ctx);

   upscaler_ctx_t* upscaler_ctx = new_upscaler_ctx("C:\\Users\\PC\\Downloads\\RealESRGAN_x4plus_anime_6B.pth", false, false, 16);

    int upscale_factor = 4; // unused for RealESRGAN_x4plus_anime_6B.pth

    for (int i = 0; i < num_results; i++) {
        if (results[i].data == nullptr) {
            continue;
        }

        sd_image_t current_image = results[i];
        sd_image_t upscaled_image = upscale(upscaler_ctx, current_image, upscale_factor);
        if (upscaled_image.data == nullptr) {
            printf("upscale failed\n");
            break;
        }
        free(current_image.data);

        results[i] = upscaled_image; // Set the final upscaled image as the result
    }

    free_upscaler_ctx(upscaler_ctx);


  for (int i = 0; i < num_results; i++) {
    if (results[i].data == nullptr) {
      continue;
    }
    int write_ok;
    std::string final_image_path = "C:\\Users\\PC\\Downloads\\output.png";
    write_ok = stbi_write_png(final_image_path.c_str(), results[i].width, results[i].height, results[i].channel, results[i].data, 0, nullptr);
  }

  for (int i = 0; i < num_results; i++) {
    free(results[i].data);
    results[i].data = nullptr;
  }
  free(results);
}
