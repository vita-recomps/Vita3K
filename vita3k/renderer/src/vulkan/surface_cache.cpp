// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#include <renderer/vulkan/surface_cache.h>

#include <gxm/functions.h>
#include <renderer/vulkan/gxm_to_vulkan.h>
#include <renderer/vulkan/state.h>
#include <renderer/vulkan/types.h>
#include <vkutil/vkutil.h>

#include <vulkan/vulkan_format_traits.hpp>

#include <util/align.h>
#include <util/log.h>
#include <util/vector_utils.h>

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <future>
#include <map>
#include <mutex>
#include <set>

extern "C" {
#include <libswscale/swscale.h>
}

static bool format_support_surface_sync(SceGxmColorBaseFormat format) {
    // we use rgba16 to emulate this format, don't even try to convert it back for now
    return format != SCE_GXM_COLOR_BASE_FORMAT_U2F10F10F10;
}

static bool format_support_swizzle(SceGxmColorBaseFormat format) {
    // do we support something more than the identity swizzle
    // for now we do not support any texture whose component size
    // are all not the same or not a multiple of a byte
    return format != SCE_GXM_COLOR_BASE_FORMAT_U2F10F10F10
        && format != SCE_GXM_COLOR_BASE_FORMAT_U2U10U10U10
        && format != SCE_GXM_COLOR_BASE_FORMAT_U4U4U4U4
        && format != SCE_GXM_COLOR_BASE_FORMAT_U1U5U5U5
        && format != SCE_GXM_COLOR_BASE_FORMAT_SE5M9M9M9
        && format != SCE_GXM_COLOR_BASE_FORMAT_F11F11F10
        && format != SCE_GXM_COLOR_BASE_FORMAT_U5U6U5;
}

static bool format_need_additional_memory(SceGxmColorBaseFormat format) {
    // we are using 4-component surfaces to emulate them
    // so we can't simply use the allocated memory for them
    return format == SCE_GXM_COLOR_BASE_FORMAT_U8U8U8;
}

namespace renderer::vulkan {

// SSD_SYNC_TRACE=1: log what surface sync copies back and why textures miss the surface cache
static bool sync_trace() {
    static const bool on = std::getenv("SSD_SYNC_TRACE") != nullptr;
    return on;
}

static void trace_once(const std::string &key, const std::string &text) {
    static std::mutex m;
    static std::set<std::string> seen;
    std::lock_guard<std::mutex> lock(m);
    if (seen.insert(key).second)
        LOG_INFO("sync-trace: {}", text);
}

static void protect_surface(MemState &mem, ColorSurfaceCacheInfo &info) {
    const bool trap_reads = (info.tiling == SurfaceTiling::Linear
        && format_support_surface_sync(info.format));

    uint32_t addr_start = align(info.data.address(), KiB(4));
    uint32_t addr_end = align_down(info.data.address() + info.total_bytes, KiB(4));
    bool small_surface = addr_start >= addr_end;
    if (small_surface) {
        // we still need to protect something, even if it's not completely accurate
        addr_start = align_down(info.data.address(), KiB(4));
        addr_end = align(info.data.address() + info.total_bytes, KiB(4));
    }

    // Use MemPerm::None to trap both reads and writes for surfaces that support sync,
    // MemPerm::ReadOnly to trap only writes for other surfaces
    MemPerm perm = trap_reads ? MemPerm::None : MemPerm::ReadOnly;
    std::shared_ptr<bool> need_sync = trap_reads ? info.need_surface_sync : nullptr;
    // Don't track dirty for small surfaces to avoid false positives from unrelated writes
    std::shared_ptr<bool> dirty = small_surface ? nullptr : info.dirty;

    add_protect(mem, addr_start, addr_end - addr_start, perm,
        [dirty, need_sync, base = info.data.address(), w = info.original_width, h = info.original_height,
            fmt = static_cast<int>(info.format)](Address addr, bool write) {
            if (write && dirty)
                *dirty = true;
            if (need_sync) {
                if (sync_trace() && !*need_sync)
                    trace_once(fmt::format("trap {:x} {}", base, write), fmt::format("{} of surface {:#x} {}x{} fmt {:#x} at {:#x} arms the sync",
                                                                              write ? "write" : "read", base, w, h, fmt, addr));
                *need_sync = true;
            }
            return true;
        });
}

ColorSurfaceCacheInfo::~ColorSurfaceCacheInfo() {
    sws_freeContext(sws_context);
}

void VKSurfaceCache::destroy_framebuffers(vk::ImageView view) {
    vkutil::DestroyQueue &destroy_queue = state.frame().destroy_queue;
    for (auto it = framebuffer_array.begin(); it != framebuffer_array.end();) {
        // if the color of depth-stencil match the one of the render_target, this won't be used anymore
        if (it->first.first == view || it->first.second == view) {
            destroy_queue.add(it->second.standard);
            destroy_queue.add(it->second.shader_interlock);
            it = framebuffer_array.erase(it);
        } else {
            it = std::next(it);
        }
    }
}

void VKSurfaceCache::destroy_surface(ColorSurfaceCacheInfo &info) {
    vkutil::DestroyQueue &destroy_queue = state.frame().destroy_queue;

    // don't forget to destroy in the right order
    for (auto &casted : info.casted_textures) {
        destroy_queue.add_buffer(casted.transition_buffer);
        destroy_queue.add_image(casted.texture);
    }
    info.casted_textures.clear();

    destroy_queue.add(info.alternate_view);
    if (info.storage_view) {
        destroy_queue.add(info.storage_view);
        info.storage_view = nullptr;
    }
    if (info.white_view) {
        destroy_queue.add(info.white_view);
        info.white_view = nullptr;
    }

    destroy_framebuffers(info.texture.view);
    destroy_queue.add_image(info.texture);
}

void VKSurfaceCache::destroy_surface(DepthStencilSurfaceCacheInfo &info) {
    vkutil::DestroyQueue &destroy_queue = state.frame().destroy_queue;

    for (auto &read_only : info.read_surfaces) {
        destroy_queue.add_image(read_only.stencil_view);
        destroy_queue.add_image(read_only.depth_view);
    }
    info.read_surfaces.clear();

    destroy_queue.add(info.depth_view);
    destroy_queue.add(info.stencil_view);

    destroy_framebuffers(info.texture.view);
    destroy_queue.add_image(info.texture);
    destroy_queue.add_image(info.stencil_native);
    destroy_queue.add_image(info.stencil_scaled);
    destroy_queue.add_buffer(info.stencil_staging);
}

VKSurfaceCache::VKSurfaceCache(VKState &state)
    : state(state) {
    color_surface_queue.init(max_surfaces_allowed);
    ds_surface_queue.init(max_surfaces_allowed);
}

void VKSurfaceCache::cleanup() {
    for (auto &[key, fb] : framebuffer_array) {
        state.device.destroy(fb.standard);
        state.device.destroy(fb.shader_interlock);
    }
    framebuffer_array.clear();

    for (auto &item : color_surface_queue.items) {
        auto &info = item.content;
        for (auto &casted : info.casted_textures) {
            casted.transition_buffer.destroy();
            casted.texture.destroy();
        }
        info.casted_textures.clear();

        if (info.alternate_view) {
            state.device.destroy(info.alternate_view);
            info.alternate_view = nullptr;
        }
        if (info.storage_view) {
            state.device.destroy(info.storage_view);
            info.storage_view = nullptr;
        }
        if (info.white_view) {
            state.device.destroy(info.white_view);
            info.white_view = nullptr;
        }

        if (info.blit_image)
            info.blit_image->destroy();
        if (info.copy_buffer)
            info.copy_buffer->destroy();

        info.texture.destroy();
    }

    for (auto &item : ds_surface_queue.items) {
        auto &info = item.content;
        for (auto &read_surface : info.read_surfaces) {
            read_surface.depth_view.destroy();
            read_surface.stencil_view.destroy();
        }
        info.read_surfaces.clear();

        if (info.depth_view) {
            state.device.destroy(info.depth_view);
            info.depth_view = nullptr;
        }
        if (info.stencil_view) {
            state.device.destroy(info.stencil_view);
            info.stencil_view = nullptr;
        }

        info.texture.destroy();
    }

    color_address_lookup.clear();
    depth_address_lookup.clear();
    stencil_address_lookup.clear();
    cpu_surfaces_changed.clear();
    target = nullptr;
    last_written_surface = nullptr;
}

SurfaceRetrieveResult VKSurfaceCache::retrieve_color_surface_for_framebuffer(MemState &mem, SceGxmColorSurface *color) {
    // shader interlock loads and stores the surface as a storage image and does the sRGB conversions itself, so an sRGB
    // surface gets a linear view for it (Killzone Mercenary's character shadows: an sRGB view decoded each load a second
    // time, and each multiply into the occlusion map darkened it further, to a blob under the character)
    const auto storage_view_of = [&](ColorSurfaceCacheInfo &info, vk::Format view_format) -> vk::ImageView {
        if (!state.features.support_shader_interlock || view_format != vk::Format::eR8G8B8A8Srgb)
            return nullptr;
        if (!info.storage_view) {
            vk::ImageViewCreateInfo view_info{
                .image = info.texture.image,
                .viewType = vk::ImageViewType::e2D,
                .format = vk::Format::eR8G8B8A8Unorm,
                .components = vkutil::default_comp_mapping,
                .subresourceRange = vkutil::color_subresource_range
            };
            info.storage_view = state.device.createImageView(view_info);
        }
        return info.storage_view;
    };

    // Create the key to access the cache struct
    const uint32_t address = color->data.address();

    const uint32_t original_width = color->width;
    const uint32_t original_height = color->height;

    uint32_t width = static_cast<uint32_t>(original_width * state.res_multiplier);
    uint32_t height = static_cast<uint32_t>(original_height * state.res_multiplier);

    bool overlap = true;

    // Of course, this works under the assumption that range must be unique :D
    auto ite = color_address_lookup.upper_bound(address);
    if (ite == color_address_lookup.begin())
        // no match
        overlap = false;
    else
        --ite;
    // ite is now the first item with an address lower or equal to key

    overlap = (overlap && (ite->first + ite->second->total_bytes) > address);

    const SceGxmColorBaseFormat base_format = gxm::get_base_format(color->colorFormat);
    vk::Format vk_format = color::translate_format(base_format);

    SurfaceTiling tiling;
    if (color->surfaceType == SCE_GXM_COLOR_SURFACE_LINEAR)
        tiling = SurfaceTiling::Linear;
    else if (color->surfaceType == SCE_GXM_COLOR_SURFACE_SWIZZLED)
        tiling = SurfaceTiling::Swizzled;
    else
        tiling = SurfaceTiling::Tiled;

    const bool is_srgb = color->gamma != 0;
    if (is_srgb) {
        if (vk_format == vk::Format::eR8G8B8A8Unorm) {
            vk_format = vk::Format::eR8G8B8A8Srgb;
        } else {
            LOG_WARN_ONCE("Trying to use gamma correction with non-compatible format {}", vk::to_string(vk_format));
        }
    }

    uint32_t bytes_per_stride = color->strideInPixels * gxm::bits_per_pixel(base_format) / 8;
    uint32_t total_surface_size = bytes_per_stride * original_height;

    VKContext *context = reinterpret_cast<VKContext *>(state.context);

    if (overlap) {
        ColorSurfaceCacheInfo &info = *ite->second;

        // There are four situations I think of:
        // 1. Different base address, lookup for write, in this case, if the cached surface range contains the given address, then
        // probably this cached surface has already been freed GPU-wise. So erase.
        // 2. Same base address, but width and height change to be larger, or format change if write. Remake a new one for both read and write situation.
        // 3. Out of cache range. In write case, create a new one, in read case, lul
        // 4. Read situation with smaller width and height, probably need to extract the needed region out.
        // 5. the surface is a gbuffer and we are currently trying to read the 2nd component, in this case key == ite->first + 4
        const bool addr_in_range_of_cache = ((address + total_surface_size) <= (ite->first + info.total_bytes + 4));
        const bool cache_probably_freed = (ite->first != address) && addr_in_range_of_cache;
        const bool surface_extent_changed = info.height < height || bytes_per_stride != info.stride_bytes || tiling != info.tiling;
        bool surface_stat_changed = false;

        if (ite->first == address)
            surface_stat_changed = surface_extent_changed || info.width < width || base_format != info.format;

        const bool invalidated = cache_probably_freed || surface_stat_changed || !addr_in_range_of_cache;
        if (invalidated) {
            destroy_surface(info);
            color_address_lookup.erase(ite);
            color_surface_queue.set_as_lru(&info);
        } else {
            // VITA3K_FORCE_SYNC=<hex address>[,...]: these colour surfaces are copied back to guest memory at the end
            // of every scene rendering them, as if the CPU read them (debugging aid: dump them with v3kdrive memdump)
            static const std::string force_sync = [] {
                const char *v = std::getenv("VITA3K_FORCE_SYNC");
                return v ? "," + std::string(v) + "," : std::string();
            }();
            if (!force_sync.empty() && force_sync.find(fmt::format(",{:x},", address)) != std::string::npos && info.need_surface_sync) {
                *info.need_surface_sync = true;
                info.gpu_read_sync_only = false;
            }
            color_surface_queue.set_as_mru(&info);

            if (info.data && *info.dirty)
                protect_surface(mem, info);
            *info.dirty = false;

            last_written_surface = &info;

            // if this surface has not been rendered to for the last 60 frames, consider it is not safe not to render all shaders to it
            constexpr uint64_t big_delay_between_frames = 60;
            state.pipeline_cache.can_use_deferred_compilation = context->frame_timestamp - info.last_frame_rendered < big_delay_between_frames;
            info.last_frame_rendered = context->frame_timestamp;

            if (vk_format == info.texture.format) {
                return { info.texture.view, &info.texture, storage_view_of(info, vk_format) };
            } else {
                // using both srgb/linear
                if (!info.alternate_view) {
                    vk::ImageViewCreateInfo view_info{
                        .image = info.texture.image,
                        .viewType = vk::ImageViewType::e2D,
                        .format = vk_format,
                        .components = vkutil::default_comp_mapping,
                        .subresourceRange = vkutil::color_subresource_range
                    };
                    info.alternate_view = state.device.createImageView(view_info);
                }

                return { info.alternate_view, &info.texture, storage_view_of(info, vk_format) };
            }
        }
    }

    // get the least recently used (probably unused) color surface
    ColorSurfaceCacheInfo &info_added = *color_surface_queue.get_lru();
    if (info_added.texture.image)
        // deferred destruction of the existing surface
        destroy_surface(info_added);
    if (info_added.data)
        color_address_lookup.erase(info_added.data.address());

    color_surface_queue.set_as_mru(&info_added);
    info_added.last_frame_rendered = context->frame_timestamp;

    color_address_lookup[address] = &info_added;

    info_added.width = width;
    info_added.height = height;
    info_added.original_width = original_width;
    info_added.original_height = original_height;
    info_added.stride_bytes = bytes_per_stride;
    info_added.data = color->data;
    info_added.total_bytes = total_surface_size;
    info_added.format = base_format;
    info_added.tiling = tiling;
    // only remember the swizzle here, it will be useful if we get to present or sample from this image with a different swizzle
    info_added.swizzle = color::translate_swizzle(color->colorFormat);

    // VITA3K_TRACE_SURFACES=1: log each colour surface created (debugging aid)
    static const bool trace_surfaces = [] {
        const char *v = std::getenv("VITA3K_TRACE_SURFACES");
        return v && v[0] == '1';
    }();
    if (trace_surfaces)
        LOG_INFO("colour surface {} {}x{} (stride {} px) format {} type {} gamma {} -> {}, frame {}", log_hex(address), original_width,
            original_height, color->strideInPixels, log_hex(static_cast<uint32_t>(color->colorFormat)), static_cast<int>(color->surfaceType),
            static_cast<int>(color->gamma), vk::to_string(vk_format), context->frame_timestamp);

    vkutil::Image &image = info_added.texture;
    image.width = width;
    image.height = height;
    image.format = vk_format;
    image.layout = vkutil::ImageLayout::Undefined;

    // we might have to create a non-srgb/linear view later if this surface is used for presentation
    const bool need_mutable = (vk_format == vk::Format::eR8G8B8A8Unorm || vk_format == vk::Format::eR8G8B8A8Srgb);
    const vk::ImageCreateFlags image_create_flags = need_mutable ? vk::ImageCreateFlagBits::eMutableFormat : vk::ImageCreateFlags();
    const void *image_info_pNext = nullptr;
    if (support_image_format_specifier && need_mutable) {
        static const vk::Format view_formats[] = { vk::Format::eR8G8B8A8Unorm, vk::Format::eR8G8B8A8Srgb };
        static const vk::ImageFormatListCreateInfoKHR image_info_formats{
            .viewFormatCount = 2,
            .pViewFormats = view_formats
        };
        image_info_pNext = &image_info_formats;
    }

    vk::ImageUsageFlags surface_usages = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eInputAttachment;
    // shader interlock reads the surface as a storage image; [debug] framebuffer_reads = subpass_storage asks for the
    // usage too (when the format allows it), which keeps AMD's colour compression off the surface
    if (state.features.support_shader_interlock
        || (state.fb_reads_storage && (state.physical_device.getFormatProperties(image.format).optimalTilingFeatures & vk::FormatFeatureFlagBits::eStorageImage)))
        surface_usages |= vk::ImageUsageFlagBits::eStorage;
    image.init_image(surface_usages, vkutil::default_comp_mapping, image_create_flags, image_info_pNext);

    // do it in the prerender if we read from this texture in the same scene (although this would be useless)
    vk::CommandBuffer cmd_buffer = context->prerender_cmd;
    // must do a first transition to draw the placeholder color
    image.transition_to(cmd_buffer, vkutil::ImageLayout::TransferDst);

    vk::ClearColorValue clear_color{ std::array<float, 4>({ 0.0f, 0.0f, 0.0f, 0.0f }) };
    cmd_buffer.clearColorImage(image.image, vk::ImageLayout::eTransferDstOptimal, clear_color, vkutil::color_subresource_range);
    image.transition_to(cmd_buffer, vkutil::ImageLayout::ColorAttachmentReadWrite);

    last_written_surface = &info_added;
    info_added.need_surface_sync.reset();
    info_added.need_surface_sync = std::make_shared<bool>(false);
    info_added.dirty = std::make_shared<bool>(false);
    info_added.gpu_read_sync_only = false;

    // we only support surface sync of linear surfaces for now
    if (!can_mprotect_mapped_memory) {
        // perform surface sync on everything
        // it is slow but well... we can't mprotect the buffer
        *info_added.need_surface_sync = color->surfaceType == SCE_GXM_COLOR_SURFACE_LINEAR;
    } else {
        protect_surface(mem, info_added);
    }

    // it's not impossible that this surface will be rendered once and only used after, so do not skip any shader on it
    state.pipeline_cache.can_use_deferred_compilation = false;

    return { info_added.texture.view, &info_added.texture, storage_view_of(info_added, vk_format) };
}

std::optional<TextureLookupResult> VKSurfaceCache::retrieve_color_surface_as_texture(const SceGxmTexture &texture, const SceGxmColorBaseFormat base_format, TextureViewport *texture_viewport) {
    // Create the key to access the cache struct
    const uint32_t address = (texture.data_addr << 2);

    const uint32_t original_width = gxm::get_width(texture);
    const uint32_t original_height = gxm::get_height(texture);

    const uint32_t width = static_cast<uint32_t>(original_width * state.res_multiplier);
    const uint32_t height = static_cast<uint32_t>(original_height * state.res_multiplier);

    bool overlap = true;
    // Of course, this works under the assumption that range must be unique :D
    auto ite = color_address_lookup.upper_bound(address);
    if (ite == color_address_lookup.begin())
        // no match
        overlap = false;
    else
        --ite;
    // ite is now the first item with an address lower or equal to key

    overlap = (overlap && (ite->first + ite->second->total_bytes) > address);

    if (!overlap)
        return std::nullopt;

    const auto miss = [&](const char *why) -> std::optional<TextureLookupResult> {
        if (sync_trace()) {
            const ColorSurfaceCacheInfo &si = *ite->second;
            trace_once(fmt::format("miss {:x} {}x{} {} {:x}", address, original_width, original_height, why, ite->first),
                fmt::format("texture {:#x} {}x{} fmt {:#x} type {:#x} misses surface {:#x} {}x{} fmt {:#x} tiling {} stride {}: {}",
                    address, original_width, original_height, static_cast<int>(base_format), static_cast<int>(texture.texture_type()),
                    ite->first, si.original_width, si.original_height, static_cast<int>(si.format), static_cast<int>(si.tiling),
                    si.stride_bytes, why));
        }
        return std::nullopt;
    };

    if (*ite->second->dirty)
        // Guest wrote to the surface backing memory since it was rendered, so GPU data is stale.
        return miss("dirty");

    // VITA3K_WHITE_SURFACES=all or a comma-separated list of surface addresses in hex (66bb2000):
    // while the file white-textures.on exists in the working folder, textures sampled from those
    // colour surfaces read as opaque white (debugging aid)
    static const std::string white_surfaces = [] {
        const char *v = std::getenv("VITA3K_WHITE_SURFACES");
        return v ? "," + std::string(v) + "," : std::string();
    }();
    if (!white_surfaces.empty() && std::filesystem::exists("white-textures.on")
        && (white_surfaces == ",all," || white_surfaces.find(fmt::format(",{:x},", ite->first)) != std::string::npos)) {
        ColorSurfaceCacheInfo &white = *ite->second;
        if (!white.white_view) {
            vk::ImageViewCreateInfo view_info{
                .image = white.texture.image,
                .viewType = vk::ImageViewType::e2D,
                .format = white.texture.format,
                .components = { vk::ComponentSwizzle::eOne, vk::ComponentSwizzle::eOne, vk::ComponentSwizzle::eOne, vk::ComponentSwizzle::eOne },
                .subresourceRange = vkutil::color_subresource_range
            };
            white.white_view = state.device.createImageView(view_info);
        }
        return TextureLookupResult{ white.white_view, white.texture.layout, white.texture.format };
    }

    const vk::ComponentMapping swizzle = texture::translate_swizzle(gxm::get_format(texture));
    vk::Format vk_format = color::translate_format(base_format);

    const bool is_srgb = texture.gamma_mode != 0;
    if (is_srgb) {
        if (vk_format == vk::Format::eR8G8B8A8Unorm) {
            vk_format = vk::Format::eR8G8B8A8Srgb;
        } else {
            LOG_WARN_ONCE("Trying to use gamma correction with non-compatible format {}", vk::to_string(vk_format));
        }
    }

    uint32_t stride_bytes = 0;
    SurfaceTiling tiling = SurfaceTiling::Swizzled;
    if (texture.texture_type() == SCE_GXM_TEXTURE_LINEAR_STRIDED) {
        stride_bytes = gxm::get_stride_in_bytes(texture);
        tiling = SurfaceTiling::Linear;
    } else {
        uint32_t pixel_stride = original_width;
        switch (texture.texture_type()) {
        case SCE_GXM_TEXTURE_LINEAR:
            // when the texture is linear, the stride should be aligned to 8 pixels
            tiling = SurfaceTiling::Linear;
            pixel_stride = align(pixel_stride, 8);
            break;
        case SCE_GXM_TEXTURE_TILED:
            // tiles are 32x32
            tiling = SurfaceTiling::Tiled;
            pixel_stride = align(pixel_stride, 32);
            break;
        case SCE_GXM_TEXTURE_SWIZZLED_ARBITRARY:
            pixel_stride = next_power_of_two(pixel_stride);
            break;
        default:
            break;
        }
        stride_bytes = pixel_stride * gxm::bits_per_pixel(base_format) / 8;
    }
    uint32_t total_surface_size = stride_bytes * original_height;

    ColorSurfaceCacheInfo &info = *ite->second;

    if ((base_format == SCE_GXM_COLOR_BASE_FORMAT_U8U8U8 || info.format == SCE_GXM_COLOR_BASE_FORMAT_U8U8U8)
        && base_format != info.format)
        // don't even try to match u8u8u8 with something else
        return miss("u8u8u8");

    if (tiling != info.tiling || info.stride_bytes != stride_bytes)
        // if the tiling is different, also don't try to match them
        // about the strides, I've yet to see a case where the byte stride is different
        return miss(tiling != info.tiling ? "tiling" : "stride");

    // Check if we can use this surface. A linear texture ends with its last row's last pixel, not a
    // whole stride further: a tile in the right part of an atlas surface (Soul Sacrifice Delta's bloom
    // chain) would otherwise overrun it, and be read from memory as it was at the last sync
    uint32_t texture_end_bytes = total_surface_size;
    if (tiling == SurfaceTiling::Linear && original_height > 0)
        texture_end_bytes = stride_bytes * (original_height - 1) + original_width * gxm::bits_per_pixel(base_format) / 8;
    bool addr_in_range_of_cache = ((address + texture_end_bytes) <= (ite->first + info.total_bytes + 4));

    if (ite->first != address && !addr_in_range_of_cache)
        // persona 4 sample from the top of a texture while the bottom wasn't rendered to, the fact that both the surface and
        // the texture start at the same location should be enough
        return miss("range");

    uint32_t bytes_per_pixel_requested = gxm::bits_per_pixel(base_format) / 8;
    uint32_t bytes_per_pixel_in_store = gxm::bits_per_pixel(info.format) / 8;

    if (std::max(bytes_per_pixel_requested, bytes_per_pixel_in_store) % std::min(bytes_per_pixel_requested, bytes_per_pixel_in_store) != 0)
        return miss("bpp");

    // TODO: this is true only for linear textures (and also kind of for tiled textures) (and in this case start_x = 0),
    // for swizzled textures this is different
    const uint32_t data_delta = address - ite->first;
    uint32_t start_sourced_line = static_cast<uint32_t>((data_delta / stride_bytes) * state.res_multiplier);
    uint32_t start_x = static_cast<uint32_t>((data_delta % stride_bytes) / bytes_per_pixel_requested * state.res_multiplier);

    if (static_cast<uint16_t>(start_sourced_line + height) > info.height)
        LOG_WARN_ONCE("Trying to use texture partially in the surface cache");

    // VITA3K_TRACE_SURFACES=1: log (once each) the textures sampled from a colour surface and how
    static const bool trace_hits = [] {
        const char *v = std::getenv("VITA3K_TRACE_SURFACES");
        return v && v[0] == '1';
    }();
    if (trace_hits) {
        static std::set<std::string> seen;
        const bool viewport = state.features.use_texture_viewport && base_format == info.format;
        const bool copied = (start_sourced_line != 0) || (start_x != 0) || (info.width != width) || (info.height != height) || (info.format != base_format);
        const char *how = viewport ? "viewport" : !copied ? "direct (or a copy if it is the render target)" : bytes_per_pixel_requested == bytes_per_pixel_in_store ? "copy" : "typeless copy";
        const std::string key = fmt::format("{:x} {}x{} {:x} {:x} {:x} {}", address, original_width, original_height,
            static_cast<uint32_t>(gxm::get_format(texture)), texture.gamma_mode, ite->first, how);
        if (seen.insert(key).second)
            LOG_INFO("texture {} {}x{} format {:#x} gamma {} -> {} reads colour surface {} (+{:#x}) {}x{} format {:#x} ({}), {}",
                log_hex(address), original_width, original_height, static_cast<uint32_t>(gxm::get_format(texture)), texture.gamma_mode,
                vk::to_string(vk_format), log_hex(ite->first), data_delta, info.original_width, info.original_height,
                static_cast<uint32_t>(info.format), vk::to_string(info.texture.format), how);
    }

    // We should be able to use this texture, so set it as mru
    color_surface_queue.set_as_mru(&info);

    const vk::ImageView color_handle_view = reinterpret_cast<VKContext *>(state.context)->current_color_view;
    const bool is_same_image = (color_handle_view == info.texture.view) || (color_handle_view == info.alternate_view);

    if (state.features.use_texture_viewport && base_format == info.format) {
        // use a texture viewport
        *texture_viewport = {
            .ratio = {
                original_width / static_cast<float>(info.original_width),
                original_height / static_cast<float>(info.original_height) },
            .offset = { start_x / static_cast<float>(info.width), start_sourced_line / static_cast<float>(info.height) }
        };

        // if everything matches
        if (vk_format == info.texture.format && swizzle == info.swizzle)
            return TextureLookupResult{
                info.texture.view,
                info.texture.layout,
                info.texture.format
            };

        // use the other view with the correct swizzle / gamma correction
        if (!info.alternate_view) {
            vk::ComponentMapping resulting_mapping = vkutil::color_to_texture_swizzle(info.swizzle, swizzle);

            vk::ImageViewCreateInfo view_info{
                .image = info.texture.image,
                .viewType = vk::ImageViewType::e2D,
                .format = vk_format,
                .components = resulting_mapping,
                .subresourceRange = vkutil::color_subresource_range
            };
            info.alternate_view = state.device.createImageView(view_info);
        }

        return TextureLookupResult{
            info.alternate_view,
            info.texture.layout,
            info.texture.format
        };
    }

    if (is_same_image || (start_sourced_line != 0) || (start_x != 0) || (info.width != width) || (info.height != height) || (info.format != base_format)) {
        const uint64_t scene_timestamp = reinterpret_cast<VKContext *>(state.context)->scene_timestamp;

        std::vector<CastedTexture> &casted_vec = info.casted_textures;

        CastedTexture *casted = nullptr;

        // Look in cast cache and grab one. The cache really does not store immediate grab on now, but rather to reduce the synchronization in the pipeline (use different texture)
        for (size_t i = 0; i < casted_vec.size();) {
            if ((casted_vec[i].cropped_height == height) && (casted_vec[i].cropped_width == width) && (casted_vec[i].cropped_y == start_sourced_line) && (casted_vec[i].cropped_x == start_x) && (casted_vec[i].format == base_format)) {
                casted = &casted_vec[i];

                if (casted->scene_timestamp == scene_timestamp) {
                    // already copied for this scene, don't do it again
                    return TextureLookupResult{
                        casted->texture.view,
                        casted->texture.layout,
                        casted->texture.format
                    };
                }

                break;
            } else {
                i++;
            }
        }

        // use prerender cmd as we can't copy an image or use pipeline barriers in a render pass
        VKContext *context = reinterpret_cast<VKContext *>(state.context);
        vk::CommandBuffer cmd_buffer = context->prerender_cmd;

        if (casted == nullptr) {
            // Try to crop + cast
            casted_vec.resize(casted_vec.size() + 1);
            casted = &casted_vec[casted_vec.size() - 1];
            *casted = CastedTexture{
                .cropped_x = start_x,
                .cropped_y = start_sourced_line,
                .cropped_width = width,
                .cropped_height = height,
                .format = base_format
            };
            casted->texture.width = width;
            casted->texture.height = height;
            casted->texture.format = vk_format;

            // find the swizzle we need to apply
            const std::uint8_t components_in_store = vk::componentCount(info.texture.format);
            const std::uint8_t components_requested = vk::componentCount(vk_format);
            vk::ComponentMapping resulting_swizzle;
            // Only take into consideration the current swizzle when it makes sense
            // (Not perfect but better than doing this all the time)
            if (bytes_per_pixel_requested == bytes_per_pixel_in_store && components_in_store == components_requested)
                resulting_swizzle = vkutil::color_to_texture_swizzle(info.swizzle, swizzle);
            else
                resulting_swizzle = swizzle;

            casted->texture.init_image(vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst, resulting_swizzle);
            casted->texture.transition_to(cmd_buffer, vkutil::ImageLayout::TransferDst);
        } else {
            casted->texture.transition_to_discard(cmd_buffer, vkutil::ImageLayout::TransferDst);
        }

        casted->scene_timestamp = scene_timestamp;

        // the surface was written by earlier scenes (as a colour attachment, or as a storage image with shader
        // interlock): make those writes visible to the copy, and keep later writes from starting before it reads
        // (without this, AMD GPUs copy half-written data)
        const vk::ImageMemoryBarrier source_barrier{
            .srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eShaderWrite,
            .dstAccessMask = vk::AccessFlagBits::eTransferRead,
            .oldLayout = vk::ImageLayout::eGeneral,
            .newLayout = vk::ImageLayout::eGeneral,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = info.texture.image,
            .subresourceRange = vkutil::color_subresource_range
        };
        cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eFragmentShader,
            vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), {}, {}, source_barrier);

        if (bytes_per_pixel_requested == bytes_per_pixel_in_store) {
            vk::ImageCopy image_copy{
                .srcSubresource = vkutil::color_subresource_layer,
                .srcOffset = { static_cast<int32_t>(start_x), static_cast<int32_t>(start_sourced_line), 0 },
                .dstSubresource = vkutil::color_subresource_layer,
                .dstOffset = { 0,
                    0,
                    0 },
                .extent = {
                    // Don't try to copy what is in the stride
                    std::min<uint32_t>(width, info.width),
                    std::min<uint32_t>(height, info.height),
                    1 }
            };
            cmd_buffer.copyImage(info.texture.image, vk::ImageLayout::eGeneral, casted->texture.image, vk::ImageLayout::eTransferDstOptimal, image_copy);
        } else {
            LOG_INFO_ONCE("Game is doing typeless copies");
            // We must use a transition buffer
            vk::DeviceSize buffer_size = stride_bytes * static_cast<size_t>(state.res_multiplier * align(height, 4)) + start_x * bytes_per_pixel_requested;
            if (!casted->transition_buffer.buffer || casted->transition_buffer.size < buffer_size) {
                // create or re-create the buffer
                state.frame().destroy_queue.add_buffer(casted->transition_buffer);
                casted->transition_buffer = vkutil::Buffer(buffer_size);
                casted->transition_buffer.init_buffer(vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eTransferSrc);
            }

            // copy the image to the buffer
            const uint32_t src_pixel_stride = static_cast<uint32_t>((info.stride_bytes / bytes_per_pixel_in_store) * state.res_multiplier);
            vk::BufferImageCopy copy_image_buffer{
                .bufferOffset = 0,
                .bufferRowLength = src_pixel_stride,
                .bufferImageHeight = height,
                .imageSubresource = vkutil::color_subresource_layer,
                .imageOffset = { 0,
                    static_cast<int32_t>(start_sourced_line),
                    0 },
                .imageExtent = { info.width, height, 1 }
            };
            cmd_buffer.copyImageToBuffer(info.texture.image, vk::ImageLayout::eGeneral, casted->transition_buffer.buffer, copy_image_buffer);

            // then the buffer to the image
            const uint32_t dst_pixel_stride = (stride_bytes / bytes_per_pixel_requested) * state.res_multiplier;
            copy_image_buffer
                .setBufferOffset(start_x * bytes_per_pixel_requested)
                .setBufferRowLength(dst_pixel_stride)
                .setImageOffset({ 0, 0, 0 })
                .setImageExtent({ width, height, 1 });
            cmd_buffer.copyBufferToImage(casted->transition_buffer.buffer, casted->texture.image, vk::ImageLayout::eTransferDstOptimal, copy_image_buffer);
        }
        // later colour writes to the surface wait for the copy to have read it
        cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
            vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eFragmentShader, vk::DependencyFlags(), {}, {}, {});
        // the copy is sampled by fragment shaders: StorageImage is the general layout with a barrier up to the
        // fragment shader (ColorAttachmentReadWrite only waits at colour output, after the shader has sampled)
        casted->texture.transition_to(cmd_buffer, vkutil::ImageLayout::StorageImage);

        return TextureLookupResult{
            casted->texture.view,
            casted->texture.layout,
            casted->texture.format
        };
    } else {
        // the renderpass external dependencies should take care of the barrier
        if (swizzle == info.swizzle && vk_format == info.texture.format)
            // we can use the same texture view
            return TextureLookupResult{
                info.texture.view,
                info.texture.layout,
                info.texture.format
            };

        if (!info.alternate_view) {
            vk::ComponentMapping resulting_mapping = vkutil::color_to_texture_swizzle(info.swizzle, swizzle);

            vk::ImageViewCreateInfo view_info{
                .image = info.texture.image,
                .viewType = vk::ImageViewType::e2D,
                .format = vk_format,
                .components = resulting_mapping,
                .subresourceRange = vkutil::color_subresource_range
            };
            info.alternate_view = state.device.createImageView(view_info);
        }

        return TextureLookupResult{
            info.alternate_view,
            vkutil::ImageLayout::ColorAttachmentReadWrite,
            vk_format
        };
    }
}

// the size of a depth-stencil surface on its scaled image: its size in memory times the resolution scale
static vk::Extent2D scaled_extent(const VKState &state, const DepthStencilSurfaceCacheInfo &info) {
    return { static_cast<uint32_t>(info.memory_width * state.res_multiplier), static_cast<uint32_t>(info.memory_height * state.res_multiplier) };
}

// The guest memory of a linear, single-sampled, stencil-only S8 surface as the GPU sees it (memory mapping): the mapped
// buffer and the offset in it, or nullptr when the stencil stays in the cached image only. At a resolution scale other
// than 1 the copies go through scaled R8_UINT images (load_scaled_stencil, store_scaled_stencil)
static const MappedMemory *stencil_memory(VKState &state, const DepthStencilSurfaceCacheInfo &info, const SceGxmDepthStencilSurface &surface, vk::DeviceSize &offset) {
    if (!state.features.enable_memory_mapping || surface.depth_data || !surface.stencil_data
        || surface.get_format() != SCE_GXM_DEPTH_STENCIL_FORMAT_S8 || info.tiling != SurfaceTiling::Linear
        || info.multisample_mode != SCE_GXM_MULTISAMPLE_NONE || info.memory_width <= 0 || info.memory_height <= 0
        || info.stride_samples < static_cast<uint32_t>(info.memory_width))
        return nullptr;
    if (state.res_multiplier == 1.0f) {
        if (info.texture.width != static_cast<uint32_t>(info.memory_width) || info.texture.height != static_cast<uint32_t>(info.memory_height))
            return nullptr;
    } else {
        const vk::Extent2D scaled = scaled_extent(state, info);
        if (scaled.width == 0 || scaled.height == 0 || info.texture.width < scaled.width || info.texture.height < scaled.height)
            return nullptr;
    }
    const Address address = surface.stencil_data.address();
    const auto it = state.mapped_memories.lower_bound(address);
    if (it == state.mapped_memories.end() || address + info.stride_samples * info.memory_height > it->first + it->second.size)
        return nullptr;
    offset = address - it->first;
    return &it->second;
}

static vk::BufferImageCopy stencil_memory_region(const DepthStencilSurfaceCacheInfo &info, vk::DeviceSize offset) {
    return vk::BufferImageCopy{
        .bufferOffset = offset,
        .bufferRowLength = info.stride_samples,
        .bufferImageHeight = static_cast<uint32_t>(info.memory_height),
        .imageSubresource = { vk::ImageAspectFlagBits::eStencil, 0, 0, 1 },
        .imageOffset = { 0, 0, 0 },
        .imageExtent = { info.texture.width, info.texture.height, 1 }
    };
}

// transfers in the scaled stencil copies follow each other
static void transfer_barrier(vk::CommandBuffer cmd) {
    const vk::MemoryBarrier barrier{ .srcAccessMask = vk::AccessFlagBits::eTransferWrite | vk::AccessFlagBits::eTransferRead,
        .dstAccessMask = vk::AccessFlagBits::eTransferWrite | vk::AccessFlagBits::eTransferRead };
    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), barrier, {}, {});
}

// (re)make the R8_UINT images and the buffer of the scaled stencil copies for the surface's sizes
static void prepare_scaled_stencil(VKState &state, DepthStencilSurfaceCacheInfo &info) {
    const vk::Extent2D scaled = scaled_extent(state, info);
    vkutil::DestroyQueue &destroy_queue = state.frame().destroy_queue;
    const auto make = [&](vkutil::Image &image, uint32_t width, uint32_t height) {
        if (image.image && (image.width != width || image.height != height))
            destroy_queue.add_image(image);
        if (!image.image) {
            image = vkutil::Image(width, height, vk::Format::eR8Uint);
            image.init_image(vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst);
        }
    };
    make(info.stencil_native, static_cast<uint32_t>(info.memory_width), static_cast<uint32_t>(info.memory_height));
    make(info.stencil_scaled, scaled.width, scaled.height);
    const vk::DeviceSize size = static_cast<vk::DeviceSize>(scaled.width) * scaled.height;
    if (info.stencil_staging.buffer && info.stencil_staging.size != size)
        destroy_queue.add_buffer(info.stencil_staging);
    if (!info.stencil_staging.buffer) {
        info.stencil_staging = vkutil::Buffer(size);
        info.stencil_staging.init_buffer(vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eTransferDst);
    }
}

static vk::ImageBlit stencil_blit(const vkutil::Image &src, const vkutil::Image &dst) {
    return vk::ImageBlit{
        .srcSubresource = vkutil::color_subresource_layer,
        .srcOffsets = std::array<vk::Offset3D, 2>{ vk::Offset3D{ 0, 0, 0 }, vk::Offset3D{ static_cast<int32_t>(src.width), static_cast<int32_t>(src.height), 1 } },
        .dstSubresource = vkutil::color_subresource_layer,
        .dstOffsets = std::array<vk::Offset3D, 2>{ vk::Offset3D{ 0, 0, 0 }, vk::Offset3D{ static_cast<int32_t>(dst.width), static_cast<int32_t>(dst.height), 1 } }
    };
}

static vk::BufferImageCopy stencil_bytes_region(uint32_t row_length, uint32_t width, uint32_t height, vk::DeviceSize offset, vk::ImageAspectFlagBits aspect) {
    return vk::BufferImageCopy{
        .bufferOffset = offset,
        .bufferRowLength = row_length,
        .bufferImageHeight = height,
        .imageSubresource = { aspect, 0, 0, 1 },
        .imageOffset = { 0, 0, 0 },
        .imageExtent = { width, height, 1 }
    };
}

// the guest's stencil bytes, scaled up into the stencil of the scaled image: memory -> R8_UINT at the memory's size ->
// nearest blit to the scaled size -> buffer -> stencil aspect. The caller has made the memory's writes visible to transfers
static void load_scaled_stencil(VKState &state, vk::CommandBuffer cmd, DepthStencilSurfaceCacheInfo &info, const MappedMemory &memory, vk::DeviceSize offset) {
    prepare_scaled_stencil(state, info);
    const vk::Extent2D scaled = scaled_extent(state, info);
    vkutil::Image &native = info.stencil_native;
    vkutil::Image &up = info.stencil_scaled;
    native.transition_to_discard(cmd, vkutil::ImageLayout::TransferDst);
    cmd.copyBufferToImage(memory.buffer, native.image, vk::ImageLayout::eTransferDstOptimal,
        stencil_bytes_region(info.stride_samples, native.width, native.height, offset, vk::ImageAspectFlagBits::eColor));
    native.transition_to(cmd, vkutil::ImageLayout::TransferSrc);
    up.transition_to_discard(cmd, vkutil::ImageLayout::TransferDst);
    cmd.blitImage(native.image, vk::ImageLayout::eTransferSrcOptimal, up.image, vk::ImageLayout::eTransferDstOptimal, stencil_blit(native, up), vk::Filter::eNearest);
    up.transition_to(cmd, vkutil::ImageLayout::TransferSrc);
    transfer_barrier(cmd);
    cmd.copyImageToBuffer(up.image, vk::ImageLayout::eTransferSrcOptimal, info.stencil_staging.buffer,
        stencil_bytes_region(scaled.width, scaled.width, scaled.height, 0, vk::ImageAspectFlagBits::eColor));
    transfer_barrier(cmd);
    info.texture.transition_to(cmd, vkutil::ImageLayout::TransferDst, vkutil::ds_subresource_range);
    cmd.copyBufferToImage(info.stencil_staging.buffer, info.texture.image, vk::ImageLayout::eTransferDstOptimal,
        stencil_bytes_region(scaled.width, scaled.width, scaled.height, 0, vk::ImageAspectFlagBits::eStencil));
}

// the reverse: the stencil of the scaled image (in TransferSrcOptimal) scaled down into the guest's memory
static void store_scaled_stencil(VKState &state, vk::CommandBuffer cmd, DepthStencilSurfaceCacheInfo &info, const MappedMemory &memory, vk::DeviceSize offset) {
    prepare_scaled_stencil(state, info);
    const vk::Extent2D scaled = scaled_extent(state, info);
    vkutil::Image &native = info.stencil_native;
    vkutil::Image &up = info.stencil_scaled;
    transfer_barrier(cmd);
    cmd.copyImageToBuffer(info.texture.image, vk::ImageLayout::eTransferSrcOptimal, info.stencil_staging.buffer,
        stencil_bytes_region(scaled.width, scaled.width, scaled.height, 0, vk::ImageAspectFlagBits::eStencil));
    transfer_barrier(cmd);
    up.transition_to_discard(cmd, vkutil::ImageLayout::TransferDst);
    cmd.copyBufferToImage(info.stencil_staging.buffer, up.image, vk::ImageLayout::eTransferDstOptimal,
        stencil_bytes_region(scaled.width, scaled.width, scaled.height, 0, vk::ImageAspectFlagBits::eColor));
    up.transition_to(cmd, vkutil::ImageLayout::TransferSrc);
    native.transition_to_discard(cmd, vkutil::ImageLayout::TransferDst);
    cmd.blitImage(up.image, vk::ImageLayout::eTransferSrcOptimal, native.image, vk::ImageLayout::eTransferDstOptimal, stencil_blit(up, native), vk::Filter::eNearest);
    native.transition_to(cmd, vkutil::ImageLayout::TransferSrc);
    cmd.copyImageToBuffer(native.image, vk::ImageLayout::eTransferSrcOptimal, memory.buffer,
        stencil_bytes_region(info.stride_samples, native.width, native.height, offset, vk::ImageAspectFlagBits::eColor));
}

// a force-loaded surface whose stencil lives in memory gets it from there (prerender cmd: before the scene, after the
// previous scenes' shader stores)
static void load_stencil_from_memory(VKState &state, vk::CommandBuffer cmd, DepthStencilSurfaceCacheInfo &info, const SceGxmDepthStencilSurface &surface) {
    vk::DeviceSize offset = 0;
    const MappedMemory *memory = surface.force_load ? stencil_memory(state, info, surface, offset) : nullptr;
    if (!memory)
        return;
    const vk::MemoryBarrier written{ .srcAccessMask = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eTransferWrite,
        .dstAccessMask = vk::AccessFlagBits::eTransferRead };
    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eTransfer,
        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), written, {}, {});
    if (state.res_multiplier != 1.0f) {
        load_scaled_stencil(state, cmd, info, *memory, offset);
    } else {
        info.texture.transition_to(cmd, vkutil::ImageLayout::TransferDst, vkutil::ds_subresource_range);
        cmd.copyBufferToImage(memory->buffer, info.texture.image, vk::ImageLayout::eTransferDstOptimal, stencil_memory_region(info, offset));
    }
    info.texture.transition_to(cmd, vkutil::ImageLayout::DepthStencilReadOnly, vkutil::ds_subresource_range);
}

SurfaceRetrieveResult VKSurfaceCache::retrieve_depth_stencil_for_framebuffer(SceGxmDepthStencilSurface *depth_stencil, const uint32_t width, const uint32_t height) {
    // when writing we use the render target size which is already upscaled
    int32_t memory_width = static_cast<int32_t>(width / state.res_multiplier);
    int32_t memory_height = static_cast<int32_t>(height / state.res_multiplier);

    const SurfaceTiling tiling = (depth_stencil->get_type() == SCE_GXM_DEPTH_STENCIL_SURFACE_LINEAR) ? SurfaceTiling::Linear : SurfaceTiling::Tiled;

    // check if MSAA is used, the depth buffer is never downscaled
    if (target->multisample_mode != SCE_GXM_MULTISAMPLE_NONE)
        memory_height *= 2;
    if (target->multisample_mode == SCE_GXM_MULTISAMPLE_4X)
        memory_width *= 2;

    const bool is_stencil_only = depth_stencil->depth_data.address() == 0;
    DepthStencilSurfaceCacheInfo *cached_info = nullptr;

    if (!is_stencil_only) {
        auto it = depth_address_lookup.find(depth_stencil->depth_data.address());
        if (it != depth_address_lookup.end())
            cached_info = it->second;
    } else {
        auto it = stencil_address_lookup.find(depth_stencil->stencil_data.address());
        if (it != stencil_address_lookup.end())
            cached_info = it->second;
    }

    if (cached_info != nullptr) {
        // this the most recently used depth-stencil surface
        ds_surface_queue.set_as_mru(cached_info);

        bool need_remake = cached_info->texture.width < width
            || cached_info->texture.height < height
            || cached_info->stride_samples != depth_stencil->get_stride()
            || cached_info->tiling != tiling;

        if (!need_remake) {
            load_stencil_from_memory(state, reinterpret_cast<VKContext *>(state.context)->prerender_cmd, *cached_info, *depth_stencil);
            return {
                cached_info->texture.view,
                &cached_info->texture
            };
        }
    } else {
        // retrieve a new depth stencil
        cached_info = ds_surface_queue.get_lru();
    }

    // erase it if it was used previously
    if (cached_info->surface.depth_data)
        depth_address_lookup.erase(cached_info->surface.depth_data.address());
    if (cached_info->surface.stencil_data)
        stencil_address_lookup.erase(cached_info->surface.stencil_data.address());
    if (cached_info->texture.image)
        destroy_surface(*cached_info);

    // update the lookup info
    ds_surface_queue.set_as_mru(cached_info);
    if (depth_stencil->depth_data)
        depth_address_lookup[depth_stencil->depth_data.address()] = cached_info;
    if (depth_stencil->stencil_data)
        stencil_address_lookup[depth_stencil->stencil_data.address()] = cached_info;

    cached_info->surface = *depth_stencil;
    cached_info->memory_width = memory_width;
    cached_info->memory_height = memory_height;
    cached_info->multisample_mode = target->multisample_mode;
    cached_info->stride_samples = depth_stencil->get_stride();
    cached_info->tiling = tiling;

    uint32_t bytes_per_sample;
    switch (depth_stencil->get_format()) {
    case SCE_GXM_DEPTH_STENCIL_FORMAT_S8:
        bytes_per_sample = 1;
        break;
    case SCE_GXM_DEPTH_STENCIL_FORMAT_D16:
        bytes_per_sample = 2;
        break;
    default:
        bytes_per_sample = 4;
        break;
    }
    cached_info->total_bytes = bytes_per_sample * depth_stencil->get_stride() * memory_height;

    // VITA3K_TRACE_SURFACES=1: log each depth-stencil surface created
    static const bool trace_ds = [] {
        const char *v = std::getenv("VITA3K_TRACE_SURFACES");
        return v && v[0] == '1';
    }();
    if (trace_ds)
        LOG_INFO("depth surface {} (stencil {}) {}x{} stride {} samples, {} bytes, msaa {}, frame {}", log_hex(depth_stencil->depth_data.address()),
            log_hex(depth_stencil->stencil_data.address()), memory_width, memory_height, depth_stencil->get_stride(), cached_info->total_bytes,
            static_cast<int>(target->multisample_mode), reinterpret_cast<VKContext *>(state.context)->frame_timestamp);

    vkutil::Image &image = cached_info->texture;

    // use prerender cmd in case we read from the depth buffer (although I really doubt this could happen)
    VKContext *context = reinterpret_cast<VKContext *>(state.context);
    vk::CommandBuffer cmd_buffer = context->prerender_cmd;

    image.width = width;
    image.height = height;
    image.format = state.deep_stencil_use;
    image.layout = vkutil::ImageLayout::Undefined;
    image.init_image(vk::ImageUsageFlagBits::eDepthStencilAttachment | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eSampled);

    image.transition_to(cmd_buffer, vkutil::ImageLayout::TransferDst, vkutil::ds_subresource_range);
    vk::ClearDepthStencilValue clear_value{
        .depth = 1.0,
        .stencil = 0
    };
    cmd_buffer.clearDepthStencilImage(image.image, vk::ImageLayout::eTransferDstOptimal, clear_value, vkutil::ds_subresource_range);
    image.transition_to(cmd_buffer, vkutil::ImageLayout::DepthStencilReadOnly, vkutil::ds_subresource_range);
    load_stencil_from_memory(state, cmd_buffer, *cached_info, *depth_stencil);

    return {
        image.view,
        &image
    };
}

std::optional<TextureLookupResult> VKSurfaceCache::retrieve_depth_stencil_as_texture(const SceGxmTexture &texture, TextureViewport *texture_viewport) {
    SceGxmTextureBaseFormat base_format = gxm::get_base_format(gxm::get_format(texture));
    bool can_be_depth = false;
    bool can_be_stencil = false;

    uint32_t bytes_per_sample = 4;
    switch (base_format) {
        // 8bit stencil
    case SCE_GXM_TEXTURE_BASE_FORMAT_U8:
    case SCE_GXM_TEXTURE_BASE_FORMAT_S8:
        bytes_per_sample = 1;
        can_be_stencil = true;
        break;
    case SCE_GXM_TEXTURE_BASE_FORMAT_U16:
        bytes_per_sample = 2;
        [[fallthrough]];
    case SCE_GXM_TEXTURE_BASE_FORMAT_X8U24:
    case SCE_GXM_TEXTURE_BASE_FORMAT_F32:
    case SCE_GXM_TEXTURE_BASE_FORMAT_F32M:
        can_be_depth = true;
        break;
    default:
        break;
    }
    int32_t memory_width = gxm::get_width(texture);
    int32_t memory_height = gxm::get_height(texture);

    SurfaceTiling tiling;
    uint32_t stride_samples;

    switch (texture.texture_type()) {
    case SCE_GXM_TEXTURE_LINEAR:
        tiling = SurfaceTiling::Linear;
        stride_samples = align(memory_width, 8);
        break;
    case SCE_GXM_TEXTURE_LINEAR_STRIDED:
        tiling = SurfaceTiling::Linear;
        stride_samples = (gxm::get_stride_in_bytes(texture) * 8) / gxm::bits_per_pixel(base_format);
        break;
    case SCE_GXM_TEXTURE_TILED:
        tiling = SurfaceTiling::Tiled;
        stride_samples = align(memory_width, 32);
        break;
    default:
        // a depth/stencil is never swizzled
        return std::nullopt;
    }

    // VITA3K_TRACE_SURFACES=1: how depth-format textures are looked up (once per address, size and stride)
    static const bool trace_depth = [] {
        const char *v = std::getenv("VITA3K_TRACE_SURFACES");
        return v && v[0] == '1';
    }();
    if (trace_depth && can_be_depth) {
        static std::set<std::string> seen;
        const uint32_t traced_address = texture.data_addr << 2;
        auto nearest = depth_address_lookup.upper_bound(traced_address);
        std::string surface = "none below";
        if (nearest != depth_address_lookup.begin()) {
            --nearest;
            surface = fmt::format("{} {}x{} stride {} samples, {} bytes", log_hex(nearest->first), nearest->second->memory_width,
                nearest->second->memory_height, nearest->second->stride_samples, nearest->second->total_bytes);
        }
        const std::string key = fmt::format("{:x} {}x{} {}", traced_address, memory_width, memory_height, stride_samples);
        if (seen.insert(key).second)
            LOG_INFO("depth texture {} {}x{} type {:#x} stride {} samples; nearest depth surface at or below: {}", log_hex(traced_address),
                memory_width, memory_height, static_cast<uint32_t>(texture.texture_type()), stride_samples, surface);
    }

    if (stride_samples % 32 != 0)
        // a depth/stencil always has a stride which is a multiple of the tile size
        return std::nullopt;

    // take upscaling into account
    uint32_t width = static_cast<uint32_t>(memory_width * state.res_multiplier);
    uint32_t height = static_cast<uint32_t>(memory_height * state.res_multiplier);
    uint32_t total_bytes = bytes_per_sample * stride_samples * memory_height;

    uint32_t address = texture.data_addr << 2;
    // VITA3K_DEPTH_ALIAS=<from>:<to> (hex): a depth texture at <from> is read from the depth surface at <to> (debugging aid)
    static const std::pair<uint32_t, uint32_t> depth_alias = [] {
        const char *v = std::getenv("VITA3K_DEPTH_ALIAS");
        if (!v || !std::strchr(v, ':'))
            return std::pair<uint32_t, uint32_t>(0, 0);
        return std::pair<uint32_t, uint32_t>(static_cast<uint32_t>(std::strtoul(v, nullptr, 16)),
            static_cast<uint32_t>(std::strtoul(std::strchr(v, ':') + 1, nullptr, 16)));
    }();
    if (depth_alias.first && address == depth_alias.first)
        address = depth_alias.second;
    uint32_t surface_address = 0;
    DepthStencilSurfaceCacheInfo *found_info = nullptr;

    // A tiled texture view can include padding beyond the surface's rendered height.
    const auto surface_rows_allocated = [](const DepthStencilSurfaceCacheInfo *info, uint32_t tile_rows) -> uint32_t {
        if (info->memory_height <= 0)
            return 0;
        const uint32_t rows = static_cast<uint32_t>(info->memory_height);
        return (info->tiling == SurfaceTiling::Tiled) ? align(rows, tile_rows) : rows;
    };

    if (can_be_depth) {
        // get the first depth surface with an address lower or equal to address
        auto it = depth_address_lookup.upper_bound(address);
        if (it != depth_address_lookup.begin()) {
            --it;

            const auto *info = it->second;
            uint32_t surface_bytes = info->total_bytes;
            if (info->memory_height > 0) {
                // A full depth view can be rounded to 32 pixel rows before MSAA expands
                // them into sample rows. SS Delta's 480x272 mode reads its 960x544
                // depth at the same address as a 960x576 X8U24 texture.
                const bool full_multisample_view = address == it->first
                    && info->multisample_mode != SCE_GXM_MULTISAMPLE_NONE
                    && base_format == SCE_GXM_TEXTURE_BASE_FORMAT_X8U24;
                const uint32_t tile_rows = full_multisample_view ? 64u : 32u;
                surface_bytes = (surface_bytes / static_cast<uint32_t>(info->memory_height)) * surface_rows_allocated(info, tile_rows);
            }

            // the texture must be contained entirely in the depth surface
            if (address + total_bytes <= it->first + surface_bytes) {
                surface_address = it->first;
                found_info = it->second;
            }
        }
    }
    if (!found_info && can_be_stencil) {
        // get the first stencil surface with an address lower or equal to address
        auto it = stencil_address_lookup.upper_bound(address);
        if (it != stencil_address_lookup.begin()) {
            --it;

            // note: we don't support sampling the stencil from a D24S8 depth-stencil
            // so we can assume any stencil uses only 1 byte per sample
            uint32_t surface_bytes = it->second->stride_samples * surface_rows_allocated(it->second, 32u) * 1;

            // the texture must be contained entirely in the stencil surface
            if (address + total_bytes <= it->first + surface_bytes) {
                surface_address = it->first;
                found_info = it->second;
            }
        }
    }

    if (found_info == nullptr)
        return std::nullopt;

    DepthStencilSurfaceCacheInfo &cached_info = *found_info;
    if (tiling != cached_info.tiling || stride_samples != cached_info.stride_samples)
        return std::nullopt;
    cached_info.sampled_as_texture = true;

    // we sample from it, set the surface as most recently used
    ds_surface_queue.set_as_mru(found_info);

    // take MSAA into account
    if (cached_info.multisample_mode != SCE_GXM_MULTISAMPLE_NONE)
        height /= 2;
    if (cached_info.multisample_mode == SCE_GXM_MULTISAMPLE_4X)
        width /= 2;

    const bool is_stencil = can_be_stencil;

    const uint32_t delta_samples = (address - surface_address) / bytes_per_sample;
    uint32_t delta_col_samples = delta_samples % stride_samples;
    uint32_t delta_row_samples = delta_samples / stride_samples;

    vk::ImageView ds_attachment = reinterpret_cast<VKContext *>(state.context)->current_ds_view;
    const bool reading_ds_attachment = cached_info.texture.view == ds_attachment;
    const bool same_dimension = memory_width == cached_info.memory_width
        && memory_height == cached_info.memory_height
        && delta_col_samples == 0
        && delta_row_samples == 0;

    if (!reading_ds_attachment && (state.features.use_texture_viewport || same_dimension)) {
        // we can just sample from the surface itself

        // we must create a new read-only view if it is not already present
        vk::ImageView &img_view = is_stencil ? cached_info.stencil_view : cached_info.depth_view;
        if (!img_view) {
            vk::ImageSubresourceRange range = vkutil::ds_subresource_range;
            range.aspectMask = is_stencil ? vk::ImageAspectFlagBits::eStencil : vk::ImageAspectFlagBits::eDepth;
            vk::ImageViewCreateInfo view_info{
                .image = cached_info.texture.image,
                .viewType = vk::ImageViewType::e2D,
                .format = state.deep_stencil_use,
                .components = {},
                .subresourceRange = range
            };
            img_view = state.device.createImageView(view_info);
        }

        const float inv_surface_width = 1 / static_cast<float>(cached_info.memory_width);
        const float inv_surface_height = 1 / static_cast<float>(cached_info.memory_height);
        if (state.features.use_texture_viewport) {
            texture_viewport->offset = {
                delta_col_samples * inv_surface_width,
                delta_row_samples * inv_surface_height
            };
            texture_viewport->ratio = {
                memory_width * inv_surface_width,
                memory_height * inv_surface_height
            };
        }

        return TextureLookupResult{
            img_view,
            vkutil::ImageLayout::DepthStencilReadOnly,
            state.deep_stencil_use
        };
    }

    const uint64_t scene_timestamp = reinterpret_cast<VKContext *>(state.context)->scene_timestamp;

    int read_surface_idx = -1;
    for (int i = 0; i < cached_info.read_surfaces.size(); i++) {
        auto &read_surface = cached_info.read_surfaces[i];
        if (read_surface.depth_view.width == width
            && read_surface.depth_view.height == height
            && read_surface.delta_row == delta_row_samples
            && read_surface.delta_col == delta_col_samples) {
            read_surface_idx = i;
            break;
        }
    }

    if (read_surface_idx == -1) {
        // no compatible read surface found

        DepthSurfaceView read_only{
            .depth_view = vkutil::Image(width, height, state.deep_stencil_use),
            .scene_timestamp = 0,
            .delta_col = delta_col_samples,
            .delta_row = delta_row_samples,
        };
        // the attachment usage, never used, gives the copy the source's memory layout: copying a depth-stencil
        // attachment into an image without it lost a block on AMD (Radeon 760M). Killzone Mercenary's 240x136
        // quarter-resolution depth came out with x 0-127, y 128-135 at 0, and the soft particles that read it
        // vanished there: a faint rectangle, bottom left, all game long
        read_only.depth_view.init_image(vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eDepthStencilAttachment);
        // we want a texture view with only the depth or stencil aspect bit
        // TODO: not efficient
        state.device.destroy(read_only.depth_view.view);
        read_only.depth_view.view = nullptr;

        read_surface_idx = cached_info.read_surfaces.size();
        cached_info.read_surfaces.emplace_back(std::move(read_only));
    }

    DepthSurfaceView &read_only = cached_info.read_surfaces[read_surface_idx];
    vkutil::Image &img_view = is_stencil ? read_only.stencil_view : read_only.depth_view;

    if (!img_view.view) {
        vk::ImageSubresourceRange range = vkutil::ds_subresource_range;
        range.aspectMask = is_stencil ? vk::ImageAspectFlagBits::eStencil : vk::ImageAspectFlagBits::eDepth;
        vk::ImageViewCreateInfo view_info{
            .image = read_only.depth_view.image,
            .viewType = vk::ImageViewType::e2D,
            .format = state.deep_stencil_use,
            .components = {},
            .subresourceRange = range
        };
        img_view.view = state.device.createImageView(view_info);
        img_view.layout = vkutil::ImageLayout::SampledImage;
    }

    // copy the depth stencil only once per scene
    if (read_only.scene_timestamp == scene_timestamp)
        return TextureLookupResult{
            img_view.view,
            img_view.layout,
            img_view.format
        };

    read_only.scene_timestamp = scene_timestamp;

    // use prerender cmd as we can't copy an image or use pipeline barriers in a render pass
    VKContext *context = reinterpret_cast<VKContext *>(state.context);
    vk::CommandBuffer cmd_buffer = context->prerender_cmd;

    delta_row_samples *= state.res_multiplier;
    delta_col_samples *= state.res_multiplier;

    read_only.depth_view.transition_to_discard(cmd_buffer, vkutil::ImageLayout::TransferDst, vkutil::ds_subresource_range);

    // the depth was written as an attachment, in the depth-test stages: the layout transition's own barrier
    // (from DepthStencilReadOnly) waits only for fragment shader reads, so the copy could read it before the
    // writes land. Killzone Mercenary's soft particles then faded against a wrong depth now and then, and a
    // large particle covered the screen at full strength (a blur sweeping over it)
    const vk::ImageMemoryBarrier before_copy{
        .srcAccessMask = vk::AccessFlagBits::eDepthStencilAttachmentWrite,
        .dstAccessMask = vk::AccessFlagBits::eTransferRead,
        .oldLayout = vkutil::get_underlying_layout(cached_info.texture.layout),
        .newLayout = vk::ImageLayout::eTransferSrcOptimal,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = cached_info.texture.image,
        .subresourceRange = vkutil::ds_subresource_range
    };
    cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests | vk::PipelineStageFlagBits::eFragmentShader,
        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), {}, {}, before_copy);
    cached_info.texture.layout = vkutil::ImageLayout::TransferSrc;
    vk::ImageSubresourceLayers layers = vkutil::color_subresource_layer;
    layers.aspectMask = vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
    vk::ImageCopy image_copy{
        .srcSubresource = layers,
        .srcOffset = { static_cast<int>(delta_col_samples), static_cast<int>(delta_row_samples), 0 },
        .dstSubresource = layers,
        .dstOffset = { 0, 0, 0 },
        .extent = { std::min(width, cached_info.texture.width - delta_col_samples), std::min(height, cached_info.texture.height - delta_row_samples), 1U }
    };
    cmd_buffer.copyImage(cached_info.texture.image, vk::ImageLayout::eTransferSrcOptimal, read_only.depth_view.image, vk::ImageLayout::eTransferDstOptimal, image_copy);

    // transition back. The next pass on the surface clears, tests or writes it in the depth-test stages, which come
    // before the fragment shader the layout transition's own barrier waits at: wait there for the copy's reads
    const vk::ImageMemoryBarrier after_copy{
        .srcAccessMask = vk::AccessFlagBits::eTransferRead,
        .dstAccessMask = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite | vk::AccessFlagBits::eShaderRead,
        .oldLayout = vk::ImageLayout::eTransferSrcOptimal,
        .newLayout = vkutil::get_underlying_layout(vkutil::ImageLayout::DepthStencilReadOnly),
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = cached_info.texture.image,
        .subresourceRange = vkutil::ds_subresource_range
    };
    cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
        vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests | vk::PipelineStageFlagBits::eFragmentShader,
        vk::DependencyFlags(), {}, {}, after_copy);
    cached_info.texture.layout = vkutil::ImageLayout::DepthStencilReadOnly;
    read_only.depth_view.transition_to(cmd_buffer, vkutil::ImageLayout::SampledImage, vkutil::ds_subresource_range);

    return TextureLookupResult{
        img_view.view,
        img_view.layout,
        img_view.format
    };
}

static Framebuffer empty_framebuffer{};
Framebuffer &VKSurfaceCache::retrieve_framebuffer_handle(MemState &mem, SceGxmColorSurface *color, SceGxmDepthStencilSurface *depth_stencil,
    vk::RenderPass standard_render_pass, vk::RenderPass interlock_render_pass, vk::ImageView &color_view, vk::ImageView &ds_view) {
    if (!target) {
        LOG_ERROR("Unable to retrieve framebuffer with no active render target!");
        return empty_framebuffer;
    }

    if (!color && !depth_stencil)
        LOG_ERROR_ONCE("Depth stencil and color surface are both null!");

    // might get modified by retrieve_color_surface_for_framebuffer
    state.pipeline_cache.can_use_deferred_compilation = true;

    // First retrieve separately the color surface and ds surface
    SurfaceRetrieveResult color_result;
    SurfaceRetrieveResult ds_result;

    if (color) {
        color_result = retrieve_color_surface_for_framebuffer(mem, color);
    } else {
        color_result.view = target->color.view;
        color_result.base_image = &target->color;
    }

    if (depth_stencil) {
        ds_result = retrieve_depth_stencil_for_framebuffer(depth_stencil, target->width, target->height);
    } else {
        ds_result.view = target->depthstencil.view;
        ds_result.base_image = &target->depthstencil;
    }

    color_view = color_result.view;
    ds_view = ds_result.view;
    const vk::ImageView storage_view = color_result.storage_view ? color_result.storage_view : color_result.view;

    std::pair<vk::ImageView, vk::ImageView> key = { color_view, ds_view };
    auto it = framebuffer_array.find(key);

    if (it != framebuffer_array.end()) {
        // we already created a framebuffer for this pair
        return it->second;
    }

    // make the framebuffer as big as possible
    const uint32_t framebuffer_width = std::min(color_result.base_image->width, ds_result.base_image->width);
    const uint32_t framebuffer_height = std::min(color_result.base_image->height, ds_result.base_image->height);

    vk::FramebufferCreateInfo fb_info{
        .renderPass = standard_render_pass,
        .width = framebuffer_width,
        .height = framebuffer_height,
        .layers = 1
    };
    vk::ImageView attachments[] = { color_result.view, ds_result.view };
    fb_info.setAttachments(attachments);
    vk::Framebuffer fb_standard = state.device.createFramebuffer(fb_info);

    vk::Framebuffer fb_interlock = nullptr;
    if (state.features.support_shader_interlock) {
        // we also need to create the framebuffer for shader interlock
        fb_info.renderPass = interlock_render_pass;
        fb_info.pAttachments = &attachments[1];
        fb_info.attachmentCount = 1;
        fb_interlock = state.device.createFramebuffer(fb_info);
    }

    return (framebuffer_array[key] = { fb_standard, fb_interlock, color_result.base_image, storage_view });
}

bool VKSurfaceCache::check_for_surface(MemState &mem, Address source_address, CallbackRequestFunction &callback, Address target_address) {
    if (!state.features.enable_memory_mapping || state.disable_surface_sync)
        return false;

    if (vector_utils::find_index(cpu_surfaces_changed, source_address) == -1) {
        auto it = color_address_lookup.find(source_address);
        if (it == color_address_lookup.end())
            return false;

        auto &surface = *it->second;
        const auto &context = *static_cast<VKContext *>(state.context);
        // An older surface may have been invalidated since its last draw.
        if (surface.last_frame_rendered + MAX_FRAMES_RENDERING <= context.frame_timestamp)
            return false;

        if (!*surface.need_surface_sync) {
            // The CPU reads the image, so the copy has to reach guest RAM.
            surface.gpu_read_sync_only = false;
            submit_immediate_surface_sync(surface);
        }
    }

    // The next render command can upload the transfer destination as a texture.
    // Finish the readback and the CPU copy before that command reads guest RAM.
    auto transfer = std::make_shared<std::packaged_task<void()>>(std::move(callback));
    auto finished = transfer->get_future();
    auto run = std::make_shared<CallbackRequestFunction>([transfer] { (*transfer)(); });
    if (!state.request_queue.push(CallbackRequest{ std::move(run), true }))
        return true;

    while (finished.wait_for(std::chrono::milliseconds(100)) != std::future_status::ready) {
        if (state.request_queue.is_aborted())
            return true;
    }
    finished.get();

    if (target_address)
        cpu_surfaces_changed.push_back(target_address);

    return true;
}

void VKSurfaceCache::trace_uniform_alias(Address address, uint32_t size, bool vertex_shader, int block_num) {
    static const bool on = [] {
        const char *v = std::getenv("VITA3K_TRACE_SURFACES");
        return v && v[0] == '1';
    }();
    if (!on)
        return;
    // a size of 0: a buffer the shader reads with memory loads, its extent unknown
    auto it = color_address_lookup.upper_bound(address + (size ? size - 1 : 0));
    if (it == color_address_lookup.begin())
        return;
    --it;
    const ColorSurfaceCacheInfo &surface = *it->second;
    if (it->first + surface.total_bytes <= address)
        return;
    static std::set<std::pair<Address, Address>> seen;
    if (!seen.insert({ address, it->first }).second)
        return;
    const VKContext &context = *static_cast<VKContext *>(state.context);
    LOG_INFO("uniform alias: {} block {} at {} ({} bytes) reads colour surface {} (+{:#x}) {}x{} format {:#x}, rendered frame {}, now {}, surface sync {}",
        vertex_shader ? "vertex" : "fragment", block_num, log_hex(address), size, log_hex(it->first), address - it->first,
        surface.original_width, surface.original_height, static_cast<uint32_t>(surface.format), surface.last_frame_rendered,
        context.frame_timestamp, surface.need_surface_sync && *surface.need_surface_sync);
}

void VKSurfaceCache::submit_immediate_surface_sync(ColorSurfaceCacheInfo &surface) {
    VKContext &context = *static_cast<VKContext *>(state.context);

    // first send the command to sync the surface with the GPU
    *surface.need_surface_sync = true;

    // a command list may be being recorded (a draw's uniform buffer): keep it, and the surface its
    // scene writes
    vk::CommandBuffer prev_cmd = context.render_cmd;
    ColorSurfaceCacheInfo *prev_last_written = last_written_surface;

    // for the time being, just create a temp command buffer / fence
    // That's not the best approach but I guess it works
    vk::CommandBuffer surface_cmd = nullptr;
    vk::Fence fence = state.device.createFence({});
    ColorSurfaceCacheInfo *returned_info = nullptr;
    {
        std::lock_guard<std::mutex> lock(state.multithread_pool_mutex);
        surface_cmd = vkutil::create_single_time_command(state.device, state.multithread_command_pool);

        context.render_cmd = surface_cmd;
        last_written_surface = &surface;
        returned_info = perform_surface_sync();
        context.render_cmd = prev_cmd;
        last_written_surface = (prev_last_written == &surface) ? nullptr : prev_last_written;

        surface_cmd.end();
    }
    // submit this command
    vk::SubmitInfo submit_info{};
    submit_info.setCommandBuffers(surface_cmd);
    {
        std::lock_guard<std::mutex> lock(state.queue_mutex);
        state.general_queue.submit(submit_info, fence);
    }

    // now we need to wait for the fence, then destroy it along with the command buffer
    // to prevent memory leaks
    CallbackRequestFunction vk_callback = [&state = this->state, fence, surface_cmd]() {
        auto result = state.device.waitForFences(fence, vk::True, std::numeric_limits<uint64_t>::max());
        if (result != vk::Result::eSuccess)
            LOG_ERROR("Could not wait for fences.");

        // destroy the objects
        state.device.destroyFence(fence);

        std::lock_guard<std::mutex> lock(state.multithread_pool_mutex);
        state.device.freeCommandBuffers(state.multithread_command_pool, surface_cmd);
    };
    state.request_queue.push(CallbackRequest{ std::make_shared<CallbackRequestFunction>(std::move(vk_callback)) });

    // double-buffer: the copy above went to the GPU's buffer; guest RAM gets it here, once the fence
    // above has passed, as the end of a scene does (VKContext::submit_command_buffer). Without it a
    // surface rendered once and read after (Phantasy Star Nova's player textures, sampled from guest
    // RAM as compressed textures) never reaches guest RAM
    if (returned_info && returned_info->need_buffer_sync && state.mapping_method == MappingMethod::DoubleBuffer) {
        const vkutil::Buffer *readback = returned_info->readback_buffer.get();
        const uint32_t size = static_cast<uint32_t>(returned_info->total_bytes);
        if (readback && readback->mapped_data && readback->size >= size)
            state.request_queue.push(BufferSyncRequest{ returned_info->data.address(), size, static_cast<const uint8_t *>(readback->mapped_data) });
        else
            state.request_queue.push(BufferSyncRequest{ returned_info->data.address(), size });
    }

    if (returned_info)
        state.request_queue.push(PostSurfaceSyncRequest{ returned_info });
}

bool VKSurfaceCache::sync_surface_for_gpu_read(Address address, uint32_t size) {
    if (!state.features.enable_memory_mapping || state.disable_surface_sync)
        return false;

    // the surface with the highest address at or below the range
    auto it = color_address_lookup.upper_bound(address);
    if (it == color_address_lookup.begin())
        return false;
    --it;

    ColorSurfaceCacheInfo &surface = *it->second;
    if (it->first != address) {
        // inside the surface: a buffer the shader reads with memory loads has no size (0); a small
        // one is more likely unrelated data next to the surface than a read of it
        constexpr uint32_t min_surface_read_size = 16 * 1024;
        const bool contained = address >= it->first && static_cast<uint64_t>(address) + size <= static_cast<uint64_t>(it->first) + surface.total_bytes;
        if (!contained || (size != 0 && size < min_surface_read_size))
            return false;
    }
    if (!format_support_surface_sync(surface.format))
        return false;

    VKContext &context = *static_cast<VKContext *>(state.context);
    // not rendered recently: its memory is as up to date as it gets
    if (surface.last_frame_rendered + MAX_FRAMES_RENDERING <= context.frame_timestamp)
        return false;

    // once need_surface_sync is set, the end of every scene rendering the surface syncs it
    // (perform_surface_sync), so only the first read needs this
    if (!*surface.need_surface_sync) {
        surface.gpu_read_sync_only = true;
        submit_immediate_surface_sync(surface);
    }
    return true;
}

ColorSurfaceCacheInfo *VKSurfaceCache::perform_surface_sync() {
    // surface sync is supported only if memory mapping is enabled
    if (!state.features.enable_memory_mapping)
        return nullptr;

    if (last_written_surface == nullptr || !*last_written_surface->need_surface_sync)
        return nullptr;

    VKContext *context = reinterpret_cast<VKContext *>(state.context);
    vk::CommandBuffer cmd_buffer = context->render_cmd;

    vk::Image image_to_copy = last_written_surface->texture.image;
    vk::ImageLayout image_layout = vk::ImageLayout::eGeneral;

    // the render pass that just ended wrote the surface (as a colour attachment, or as a storage image with shader
    // interlock), and its end makes nothing visible to a transfer: without this barrier, AMD GPUs copy data still in
    // the colour caches, and the guest memory (which later scenes read through buffer device addresses) gets garbage
    const vk::ImageMemoryBarrier before_copy{
        .srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eShaderWrite,
        .dstAccessMask = vk::AccessFlagBits::eTransferRead,
        .oldLayout = vk::ImageLayout::eGeneral,
        .newLayout = vk::ImageLayout::eGeneral,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image_to_copy,
        .subresourceRange = vkutil::color_subresource_range
    };
    cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eFragmentShader,
        vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), {}, {}, before_copy);

    // this works for surface swizzles
    bool is_swizzle_identity = last_written_surface->swizzle.r == vk::ComponentSwizzle::eR;
    if (!is_swizzle_identity && !format_support_swizzle(last_written_surface->format)) {
        LOG_WARN_ONCE("Surface sync with swizzle not support on {}", vk::to_string(last_written_surface->texture.format));

        is_swizzle_identity = true;
    }

    if (state.res_multiplier != 1.0f) {
        // scale back the image using a blit command first

        if (!last_written_surface->blit_image)
            last_written_surface->blit_image = std::make_unique<vkutil::Image>();

        vkutil::Image &blit_image = *last_written_surface->blit_image;

        // a cache entry keeps its blit image when its address is reused for a surface of another format or size:
        // an image made for the old one would convert the data. Killzone Mercenary's HDR scene (RGBA16F) kept the
        // sRGB RGBA8 image of the surface before it at that address, so at a resolution scale above 1 its memory
        // got 8-bit pixels where the game's post-processing reads 16-bit floats (magenta over the picture)
        if (blit_image.image
            && (blit_image.format != last_written_surface->texture.format || blit_image.width != last_written_surface->original_width
                || blit_image.height != last_written_surface->original_height))
            state.frame().destroy_queue.add_image(blit_image);

        if (!blit_image.image) {
            blit_image.format = last_written_surface->texture.format;
            blit_image.width = last_written_surface->original_width;
            blit_image.height = last_written_surface->original_height;

            blit_image.init_image(vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst);
            blit_image.transition_to(cmd_buffer, vkutil::ImageLayout::TransferDst);
        } else {
            blit_image.transition_to_discard(cmd_buffer, vkutil::ImageLayout::TransferDst);
        }

        vk::ImageBlit blit{
            .srcSubresource = vkutil::color_subresource_layer,
            .srcOffsets = std::array<vk::Offset3D, 2>{ vk::Offset3D{ 0, 0, 0 }, vk::Offset3D{ last_written_surface->width, last_written_surface->height, 1 } },
            .dstSubresource = vkutil::color_subresource_layer,
            .dstOffsets = std::array<vk::Offset3D, 2>{ vk::Offset3D{ 0, 0, 0 }, vk::Offset3D{ last_written_surface->original_width, last_written_surface->original_height, 1 } },
        };
        // Apply nearest filter for the time being, linear might be better if we have no data in the texture tho
        cmd_buffer.blitImage(image_to_copy, image_layout, blit_image.image, vk::ImageLayout::eTransferDstOptimal, blit, vk::Filter::eNearest);

        blit_image.transition_to(cmd_buffer, vkutil::ImageLayout::TransferSrc);
        image_to_copy = blit_image.image;
        image_layout = vk::ImageLayout::eTransferSrcOptimal;
    }

    vk::Buffer buffer;
    uint32_t offset;
    if (format_need_additional_memory(last_written_surface->format)) {
        if (!last_written_surface->copy_buffer)
            last_written_surface->copy_buffer = std::make_unique<vkutil::Buffer>();

        vkutil::Buffer &copy_buffer = *last_written_surface->copy_buffer;

        if (!copy_buffer.buffer) {
            copy_buffer.size = last_written_surface->stride_bytes * last_written_surface->original_height;
            copy_buffer.init_buffer(vk::BufferUsageFlagBits::eTransferDst, vkutil::vma_mapped_alloc);
        }

        buffer = copy_buffer.buffer;
        offset = 0;

        last_written_surface->need_buffer_sync = false;
        last_written_surface->need_post_surface_sync = true;
    } else {
        // a surface synced only for the GPU's reads stays out of guest RAM
        last_written_surface->need_buffer_sync = !last_written_surface->gpu_read_sync_only;
        // VITA3K_NO_READBACK=<surface address in hex>,...: these surfaces never reach guest RAM, so the CPU keeps
        // reading what was there (debugging aid: does a game decision follow a read-back value?)
        static const std::vector<uint32_t> no_readback = [] {
            std::vector<uint32_t> list;
            if (const char *v = std::getenv("VITA3K_NO_READBACK")) {
                std::stringstream ss(v);
                std::string item;
                while (std::getline(ss, item, ','))
                    list.push_back(static_cast<uint32_t>(std::strtoul(item.c_str(), nullptr, 16)));
            }
            return list;
        }();
        if (std::find(no_readback.begin(), no_readback.end(), last_written_surface->data.address()) != no_readback.end())
            last_written_surface->need_buffer_sync = false;
        last_written_surface->need_post_surface_sync = !is_swizzle_identity && !last_written_surface->gpu_read_sync_only;
        std::tie(buffer, offset) = state.get_matching_mapping(last_written_surface->data);
    }
    const uint32_t pixel_stride = (last_written_surface->stride_bytes * 8) / gxm::bits_per_pixel(last_written_surface->format);
    if (sync_trace()) {
        static std::map<uint32_t, uint64_t> counts;
        static uint64_t total = 0;
        counts[last_written_surface->data.address()]++;
        if (++total % 600 == 0) {
            std::string list;
            for (const auto &[a, n] : counts)
                list += fmt::format(" {:#x}x{}", a, n);
            LOG_INFO("sync-trace: {} syncs so far:{}", total, list);
        }
        trace_once(fmt::format("sync {:x}", last_written_surface->data.address()),
            fmt::format("syncing surface {:#x} {}x{} fmt {:#x} stride {} ({} x scale)", last_written_surface->data.address(),
                last_written_surface->original_width, last_written_surface->original_height,
                static_cast<int>(last_written_surface->format), last_written_surface->stride_bytes, state.res_multiplier));
    }
    vk::BufferImageCopy copy{
        .bufferOffset = offset,
        .bufferRowLength = pixel_stride,
        .bufferImageHeight = last_written_surface->original_height,
        .imageSubresource = vkutil::color_subresource_layer,
        .imageOffset = { 0, 0, 0 },
        .imageExtent = { last_written_surface->original_width, last_written_surface->original_height, 1 }
    };
    cmd_buffer.copyImageToBuffer(image_to_copy, image_layout, buffer, copy);

    if (last_written_surface->need_buffer_sync) {
        // the CPU reads its copy from a buffer of its own in cached system memory: reading the mapped
        // buffer, which may be in video memory, costs milliseconds per frame on a discrete GPU
        const uint32_t readback_size = last_written_surface->stride_bytes * last_written_surface->original_height;
        if (!last_written_surface->readback_buffer || last_written_surface->readback_buffer->size < readback_size) {
            last_written_surface->readback_buffer = std::make_unique<vkutil::Buffer>(readback_size);
            last_written_surface->readback_buffer->init_buffer(vk::BufferUsageFlagBits::eTransferDst, vkutil::vma_readback_alloc);
        }
        copy.bufferOffset = 0;
        cmd_buffer.copyImageToBuffer(image_to_copy, image_layout, last_written_surface->readback_buffer->buffer, copy);
    }

    // the copies must be complete and visible before anything reads the buffers (shaders through buffer device
    // addresses, the CPU) or writes the surface again
    const vk::MemoryBarrier after_copy{
        .srcAccessMask = vk::AccessFlagBits::eTransferWrite | vk::AccessFlagBits::eTransferRead,
        .dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead
    };
    cmd_buffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
        vk::DependencyFlags(), after_copy, {}, {});

    ColorSurfaceCacheInfo *return_value = last_written_surface;
    last_written_surface = nullptr;

    return return_value;
}

template <typename T>
static void swizzle_text_T_2(T *pixels, uint32_t nb_pixel) {
    for (uint32_t i = 0; i < nb_pixel; i++) {
        std::swap(pixels[2 * i], pixels[2 * i + 1]);
    }
}

template <typename T, size_t type>
static void swizzle_text_T_4(T *pixels, uint32_t nb_pixel) {
    for (uint32_t i = 0; i < nb_pixel; i++) {
        if constexpr (type == 0) {
            // BGRA
            std::swap(pixels[4 * i], pixels[4 * i + 2]);
        } else if constexpr (type == 1) {
            // ABGR
            std::swap(pixels[4 * i], pixels[4 * i + 3]);
            std::swap(pixels[4 * i + 1], pixels[4 * i + 2]);
        } else {
            // ARGB
            T copy[] = { pixels[4 * i],
                pixels[4 * i + 1],
                pixels[4 * i + 2],
                pixels[4 * i + 3] };
            pixels[4 * i] = copy[3];
            pixels[4 * i + 1] = copy[0];
            pixels[4 * i + 2] = copy[1];
            pixels[4 * i + 3] = copy[2];
        }
    }
}

template <typename T>
static void swizzle_text_T(T *pixels, uint32_t nb_pixel, ColorSurfaceCacheInfo *surface) {
    // there can only be 2 or 4 component textures here
    if (vk::componentCount(surface->texture.format) == 2) {
        swizzle_text_T_2<T>(pixels, nb_pixel);
    } else {
        // find the swizzle
        // swizzles are inversed
        switch (surface->swizzle.r) {
        case vk::ComponentSwizzle::eB:
            // BGRA
            swizzle_text_T_4<T, 0>(pixels, nb_pixel);
            break;
        case vk::ComponentSwizzle::eA:
            // ABGR
            swizzle_text_T_4<T, 1>(pixels, nb_pixel);
            break;
        case vk::ComponentSwizzle::eG:
            // ARGB
            swizzle_text_T_4<T, 2>(pixels, nb_pixel);
            break;
        default:
            // RGBA, nothing to swap
            break;
        }
    }
}

void VKSurfaceCache::perform_post_surface_sync(const MemState &mem, ColorSurfaceCacheInfo *surface) {
    if (surface == nullptr)
        return;

    const uint32_t pixel_stride = (surface->stride_bytes * 8) / gxm::bits_per_pixel(surface->format);
    const uint32_t nb_pixels = pixel_stride * surface->original_height;
    uint8_t *pixels = surface->data.cast<uint8_t>().get(mem);

    if (format_need_additional_memory(surface->format)) {
        // special case, use a custom function
        const bool is_swizzle_identity = surface->swizzle.r == vk::ComponentSwizzle::eR;
        if (!surface->sws_context) {
            const AVPixelFormat dst_fmt = is_swizzle_identity ? AV_PIX_FMT_RGB24 : AV_PIX_FMT_BGR24;
            surface->sws_context = sws_getContext(surface->original_width, surface->original_height, AV_PIX_FMT_RGB0, surface->original_width, surface->original_height, dst_fmt, 0, nullptr, nullptr, nullptr);
            assert(surface->sws_context != NULL);
        }

        int src_stride = pixel_stride * 4;
        int dst_stride = pixel_stride * 3;
        sws_scale(surface->sws_context, reinterpret_cast<const uint8_t *const *>(&surface->copy_buffer->mapped_data), &src_stride, 0, surface->original_height, &pixels, &dst_stride);
        return;
    }

    switch (vk::componentBits(surface->texture.format, 0)) {
    case 8:
        swizzle_text_T<uint8_t>(pixels, nb_pixels, surface);
        break;
    case 16:
        swizzle_text_T<uint16_t>(reinterpret_cast<uint16_t *>(pixels), nb_pixels, surface);
        break;
    case 32:
        swizzle_text_T<uint32_t>(reinterpret_cast<uint32_t *>(pixels), nb_pixels, surface);
        break;
    }
}

void VKSurfaceCache::destroy_associated_framebuffers(const VKRenderTarget *render_target) {
    if (!render_target)
        return;

    destroy_framebuffers(render_target->color.view);
    destroy_framebuffers(render_target->depthstencil.view);
}

vk::ImageView VKSurfaceCache::sourcing_color_surface_for_presentation(Ptr<const void> address, uint32_t pitch, Viewport &viewport) {
    // get closest surface with an address below address
    auto ite = color_address_lookup.upper_bound(address.address());
    if (ite == color_address_lookup.begin()) {
        return nullptr;
    }
    --ite;

    ColorSurfaceCacheInfo &info = *ite->second;
    if (info.data.address() + info.total_bytes <= address.address())
        // they do not overlap
        return nullptr;

    if (info.stride_bytes == pitch * 4) {
        // In assumption the format is RGBA8
        const size_t data_delta = address.address() - ite->first;
        uint32_t limited_height = viewport.height;
        if ((data_delta % (pitch * 4)) == 0) {
            uint32_t start_sourced_line = static_cast<uint32_t>((data_delta / (pitch * 4)) * state.res_multiplier);
            if ((start_sourced_line + viewport.height) > info.height) {
                // Sometimes the surface is just missing a little bit of lines
                if (start_sourced_line < info.height) {
                    // Just limit the height and display it
                    limited_height = info.height - start_sourced_line;
                } else {
                    LOG_ERROR("Trying to present non-existent segment in cached color surface!");
                    return nullptr;
                }
            }

            // Compute position in texture
            viewport.offset_x = 0;
            viewport.offset_y = start_sourced_line;
            viewport.width = std::min(viewport.width, static_cast<uint32_t>(info.width));
            viewport.height = limited_height;
            viewport.texture_width = info.width;
            viewport.texture_height = info.height;

            if (info.swizzle == vkutil::rgba_mapping && info.texture.format == vk::Format::eR8G8B8A8Unorm)
                return info.texture.view;

            if (!info.alternate_view) {
                // create a view with the right swizzle and without gamma correction
                vk::ImageViewCreateInfo view_info{
                    .image = info.texture.image,
                    .viewType = vk::ImageViewType::e2D,
                    .format = vk::Format::eR8G8B8A8Unorm,
                    .components = vkutil::color_to_texture_swizzle(info.swizzle, vkutil::rgba_mapping),
                    .subresourceRange = vkutil::color_subresource_range
                };
                info.alternate_view = state.device.createImageView(view_info);
            }

            return info.alternate_view;
        }
    }

    return nullptr;
}

std::vector<uint32_t> VKSurfaceCache::dump_frame(Ptr<const void> address, uint32_t width, uint32_t height, uint32_t pitch) {
    // get closest surface with an address below address
    auto ite = color_address_lookup.upper_bound(address.address());
    if (ite == color_address_lookup.begin()) {
        return {};
    }
    --ite;

    const ColorSurfaceCacheInfo &info = *ite->second;

    const uint32_t data_delta = address.address() - ite->first;
    const uint32_t pitch_byte = pitch * 4;
    if (info.stride_bytes != pitch_byte || data_delta % pitch_byte != 0)
        return {};

    const uint32_t line_delta = static_cast<uint32_t>((data_delta / pitch_byte) * state.res_multiplier);
    if (line_delta >= info.height)
        return {};

    const uint32_t real_height = std::min(height, info.height - line_delta);

    // the copy below writes the image's texels into a host-mapped buffer sized for width * height texels of 4 bytes:
    // an image of another texel size, or smaller than the region asked for, would have the GPU write past it
    const vk::Format format = info.texture.format;
    if (!info.texture.image || width == 0 || real_height == 0 || vk::blockSize(format) != 4 || vk::texelsPerBlock(format) != 1
        || width > info.texture.width || line_delta + real_height > info.texture.height) {
        LOG_WARN("Frame dump skipped: surface {} is {}x{} {}, the frame {}x{} from line {}", log_hex(ite->first),
            info.texture.width, info.texture.height, vk::to_string(format), width, real_height, line_delta);
        return {};
    }

    std::vector<uint32_t> frame(width * height, 0);

    // we need a temporary buffer and command buffer for this
    // this is a raii buffer, it will be destroyed at the end of this function
    vkutil::Buffer temp_buff(width * height * 4);
    temp_buff.init_buffer(vk::BufferUsageFlagBits::eTransferDst, vkutil::vma_mapped_alloc);
    vk::CommandBuffer cmd_buffer = vkutil::create_single_time_command(state.device, state.general_command_pool);

    // layout is general, we can directly copy from it
    vk::BufferImageCopy image_copy{
        .bufferOffset = 0,
        .bufferRowLength = width,
        .bufferImageHeight = height,
        .imageSubresource = vkutil::color_subresource_layer,
        .imageOffset = { 0, static_cast<int>(line_delta), 0 },
        .imageExtent = { width, real_height, 1 }
    };
    cmd_buffer.copyImageToBuffer(info.texture.image, vk::ImageLayout::eGeneral, temp_buff.buffer, image_copy);

    // this will cause a waitIdle, not an issue
    {
        std::lock_guard<std::mutex> lock(state.queue_mutex);
        vkutil::end_single_time_command(state.device, state.general_queue, state.general_command_pool, cmd_buffer);
    }

    memcpy(frame.data(), temp_buff.mapped_data, frame.size() * 4);

    return frame;
}

// copy a whole depth-stencil image to another of the same size and format, with barriers on both sides; both keep the
// layout they had (a new copy, without one, ends as a transfer destination)
static void copy_depth_stencil_image(vk::CommandBuffer cmd, vkutil::Image &src, vkutil::Image &dst) {
    const vk::PipelineStageFlags ds_stages = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests
        | vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eTransfer;
    const vk::AccessFlags ds_access = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite
        | vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
    const vk::ImageLayout src_layout = vkutil::get_underlying_layout(src.layout);
    const bool dst_new = dst.layout == vkutil::ImageLayout::Undefined;
    const vk::ImageLayout dst_layout = dst_new ? vk::ImageLayout::eTransferDstOptimal : vkutil::get_underlying_layout(dst.layout);
    const std::array<vk::ImageMemoryBarrier, 2> before{
        vk::ImageMemoryBarrier{ .srcAccessMask = ds_access, .dstAccessMask = vk::AccessFlagBits::eTransferRead,
            .oldLayout = src_layout, .newLayout = vk::ImageLayout::eTransferSrcOptimal,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = src.image, .subresourceRange = vkutil::ds_subresource_range },
        vk::ImageMemoryBarrier{ .srcAccessMask = ds_access, .dstAccessMask = vk::AccessFlagBits::eTransferWrite,
            .oldLayout = dst_new ? vk::ImageLayout::eUndefined : dst_layout, .newLayout = vk::ImageLayout::eTransferDstOptimal,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = dst.image, .subresourceRange = vkutil::ds_subresource_range }
    };
    cmd.pipelineBarrier(ds_stages, vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), {}, {}, before);
    vk::ImageSubresourceLayers layers = vkutil::color_subresource_layer;
    layers.aspectMask = vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
    const vk::ImageCopy region{
        .srcSubresource = layers,
        .dstSubresource = layers,
        .extent = { std::min(src.width, dst.width), std::min(src.height, dst.height), 1U }
    };
    cmd.copyImage(src.image, vk::ImageLayout::eTransferSrcOptimal, dst.image, vk::ImageLayout::eTransferDstOptimal, region);
    const std::array<vk::ImageMemoryBarrier, 2> after{
        vk::ImageMemoryBarrier{ .srcAccessMask = vk::AccessFlagBits::eTransferRead, .dstAccessMask = ds_access,
            .oldLayout = vk::ImageLayout::eTransferSrcOptimal, .newLayout = src_layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = src.image, .subresourceRange = vkutil::ds_subresource_range },
        vk::ImageMemoryBarrier{ .srcAccessMask = vk::AccessFlagBits::eTransferWrite, .dstAccessMask = ds_access,
            .oldLayout = vk::ImageLayout::eTransferDstOptimal, .newLayout = dst_layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = dst.image, .subresourceRange = vkutil::ds_subresource_range }
    };
    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, ds_stages, vk::DependencyFlags(), {}, {}, after);
    if (dst_new)
        dst.layout = vkutil::ImageLayout::TransferDst;
}

static DepthStencilSurfaceCacheInfo *find_depth_stencil(std::map<Address, DepthStencilSurfaceCacheInfo *> &depth_lookup,
    std::map<Address, DepthStencilSurfaceCacheInfo *> &stencil_lookup, const SceGxmDepthStencilSurface &surface) {
    if (surface.depth_data) {
        const auto it = depth_lookup.find(surface.depth_data.address());
        return it == depth_lookup.end() ? nullptr : it->second;
    }
    const auto it = stencil_lookup.find(surface.stencil_data.address());
    return it == stencil_lookup.end() ? nullptr : it->second;
}

bool VKSurfaceCache::backup_scene_depth_stencil(vk::CommandBuffer cmd, const SceGxmDepthStencilSurface &surface) {
    DepthStencilSurfaceCacheInfo *info = find_depth_stencil(depth_address_lookup, stencil_address_lookup, surface);
    if (!info || !info->sampled_as_texture || !info->texture.image)
        return false;
    if (!info->scene_backup || info->scene_backup->width != info->texture.width || info->scene_backup->height != info->texture.height) {
        info->scene_backup = std::make_unique<vkutil::Image>(info->texture.width, info->texture.height, info->texture.format);
        // with the attachment usage as the read-only copies above (a block of the copy was lost on AMD without it)
        info->scene_backup->init_image(vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eDepthStencilAttachment);
        info->scene_backup->layout = vkutil::ImageLayout::Undefined;
    }
    copy_depth_stencil_image(cmd, info->texture, *info->scene_backup);
    return true;
}

void VKSurfaceCache::restore_scene_depth_stencil(vk::CommandBuffer cmd, const SceGxmDepthStencilSurface &surface) {
    DepthStencilSurfaceCacheInfo *info = find_depth_stencil(depth_address_lookup, stencil_address_lookup, surface);
    if (!info || !info->scene_backup || info->scene_backup->layout == vkutil::ImageLayout::Undefined)
        return;
    if (info->scene_backup->width != info->texture.width || info->scene_backup->height != info->texture.height)
        return;
    copy_depth_stencil_image(cmd, *info->scene_backup, info->texture);
}

void VKSurfaceCache::store_stencil_to_memory(vk::CommandBuffer cmd, const SceGxmDepthStencilSurface &surface) {
    DepthStencilSurfaceCacheInfo *info = find_depth_stencil(depth_address_lookup, stencil_address_lookup, surface);
    vk::DeviceSize offset = 0;
    const MappedMemory *memory = (info && info->texture.image) ? stencil_memory(state, *info, surface, offset) : nullptr;
    if (!memory)
        return;
    const vk::PipelineStageFlags ds_stages = vk::PipelineStageFlagBits::eEarlyFragmentTests | vk::PipelineStageFlagBits::eLateFragmentTests
        | vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eTransfer;
    const vk::AccessFlags ds_access = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite
        | vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
    const vk::ImageLayout layout = vkutil::get_underlying_layout(info->texture.layout);
    vk::ImageMemoryBarrier barrier{ .srcAccessMask = ds_access, .dstAccessMask = vk::AccessFlagBits::eTransferRead,
        .oldLayout = layout, .newLayout = vk::ImageLayout::eTransferSrcOptimal,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = info->texture.image, .subresourceRange = vkutil::ds_subresource_range };
    cmd.pipelineBarrier(ds_stages, vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), {}, {}, barrier);
    if (state.res_multiplier != 1.0f)
        store_scaled_stencil(state, cmd, *info, *memory, offset);
    else
        cmd.copyImageToBuffer(info->texture.image, vk::ImageLayout::eTransferSrcOptimal, memory->buffer, stencil_memory_region(*info, offset));
    barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
    barrier.dstAccessMask = ds_access;
    barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
    barrier.newLayout = layout;
    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, ds_stages, vk::DependencyFlags(), {}, {}, barrier);
    // later shaders and copies read the memory
    const vk::MemoryBarrier written{ .srcAccessMask = vk::AccessFlagBits::eTransferWrite,
        .dstAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite };
    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
        vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlags(), written, {}, {});
}

} // namespace renderer::vulkan
