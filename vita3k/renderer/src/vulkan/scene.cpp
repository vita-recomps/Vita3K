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

#include <renderer/game_aspect.h>
#include <renderer/vulkan/functions.h>

#include <gxm/functions.h>
#include <renderer/vulkan/gxm_to_vulkan.h>

#include <config/state.h>
#include <spdlog/fmt/bin_to_hex.h>

#include <util/log.h>

#include <mem/functions.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <variant>

namespace renderer::vulkan {

// VITA3K_TRACE_VS=<vertex shader hash prefix> (with VITA3K_GPU_TRACE): for draws with that vertex
// shader, the trace also records its uniform block 0 and the start of its vertex stream 0 and indices,
// as the game wrote them and as the GPU-side copy holds them (double-buffer mapping)
static bool trace_this_vertex_shader(VKContext &context, MemState &mem) {
    static const std::string prefix = [] {
        const char *v = std::getenv("VITA3K_TRACE_VS");
        return std::string(v ? v : "");
    }();
    if (prefix.empty() || !gpu_trace_on() || !context.record.vertex_program)
        return false;
    return hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).rfind(prefix, 0) == 0;
}

static std::string trace_floats(const uint8_t *bytes, int count) {
    std::string out;
    for (int i = 0; i < count; i++) {
        float f;
        std::memcpy(&f, bytes + i * 4, 4);
        uint32_t bits;
        std::memcpy(&bits, bytes + i * 4, 4);
        // the raw word too: registers often hold two packed halves
        out += fmt::format("{:g} [{:08x}] ", f, bits);
    }
    return out;
}

// the GPU-side copy of guest memory (double-buffer mapping), or null
static const uint8_t *trace_gpu_copy(VKState &state, Address address, uint32_t size) {
    const auto it = state.mapped_memories.lower_bound(address);
    if (it == state.mapped_memories.end() || it->first + it->second.size < address + size)
        return nullptr;
    const auto *buffer = std::get_if<vkutil::Buffer>(&it->second.buffer_impl);
    if (!buffer || !buffer->mapped_data)
        return nullptr;
    return static_cast<const uint8_t *>(buffer->mapped_data) + (address - it->first);
}

// every frame's values, flushed as written (the in-memory trace keeps only the last lists)
static void trace_vs_line(const VKContext &context, const std::string &line) {
    static std::ofstream file("trace-vs.txt");
    file << "frame " << context.frame_timestamp << line << '\n';
    file.flush();
}

static void trace_values(VKContext &context, MemState &mem, const char *what, Address address, int floats) {
    const uint32_t size = floats * 4;
    if (!address || !is_valid_addr_range(mem, address, address + size)) {
        gpu_trace(context, fmt::format("    {} at {}: not valid guest memory", what, log_hex(address)));
        return;
    }
    const uint8_t *copy = trace_gpu_copy(context.state, address, size);
    const uint8_t *guest = Ptr<uint8_t>(address).get(mem);
    const bool same = copy && std::memcmp(copy, guest, size) == 0;
    const std::string line = fmt::format("    {} at {}: game {}| gpu {}", what, log_hex(address), trace_floats(guest, floats),
        copy ? (same ? std::string("(same)") : trace_floats(copy, floats)) : std::string("(no copy)"));
    gpu_trace(context, line);
    trace_vs_line(context, line);
}

// VITA3K_TRACE_VS: the traced vertex shader's uniform block 1 and the first word of its vertex stream 1
// (Killzone Mercenary's box shader: a table of 32-byte boxes, and the object ID indexing it)
static Address traced_vertex_block1 = 0;
static std::mutex traced_block1_mutex;
static std::map<uint64_t, Address> traced_block1_by_frame;

Address traced_block1_of_frame(uint64_t frame) {
    const std::lock_guard<std::mutex> lock(traced_block1_mutex);
    const auto it = traced_block1_by_frame.find(frame);
    return it == traced_block1_by_frame.end() ? 0 : it->second;
}
static uint32_t traced_object_id = 0;

void set_uniform_buffer(VKContext &context, MemState &mem, const ShaderProgram *program, const bool vertex_shader, const int block_num, const int size, Ptr<uint8_t> data) {
    auto offset = program->uniform_buffer_data_offsets.at(block_num);
    if (vertex_shader && trace_this_vertex_shader(context, mem)) {
        static int logged = 0;
        if (logged++ < 40)
            LOG_INFO("traced vertex shader: uniform block {} at {}: game size {}, program size {} words, {}", block_num, log_hex(data.address()), size,
                program->uniform_buffer_sizes.at(block_num), offset == static_cast<std::uint32_t>(-1) ? "not bound (no offset)" : "bound");
        if (block_num == 1)
        {
            traced_vertex_block1 = data.address();
            const std::lock_guard<std::mutex> lock(traced_block1_mutex);
            traced_block1_by_frame[context.frame_timestamp] = data.address();
            while (traced_block1_by_frame.size() > 16)
                traced_block1_by_frame.erase(traced_block1_by_frame.begin());
        }
    }
    // VITA3K_TRACE_FS_BLOCKS=<fragment shader hash prefix>: log its uniform blocks once each (debugging aid)
    static const std::string trace_fs_blocks = [] {
        const char *v = std::getenv("VITA3K_TRACE_FS_BLOCKS");
        return std::string(v ? v : "");
    }();
    if (!vertex_shader && !trace_fs_blocks.empty() && context.record.fragment_program
        && hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).rfind(trace_fs_blocks, 0) == 0) {
        static std::set<std::string> seen;
        const std::string key = fmt::format("{} {:x} {}", block_num, data.address(), size);
        if (seen.insert(key).second)
            LOG_INFO("fs {} uniform block {} at {}: game size {}, program size {} words{}", trace_fs_blocks, block_num, log_hex(data.address()), size,
                program->uniform_buffer_sizes.at(block_num), offset == static_cast<std::uint32_t>(-1) ? " (not bound)" : "");
    }
    // VITA3K_TRACE_FS_UNIFORMS=<fragment shader hash prefix>: log the first 8 floats of its uniform block 0, as the game
    // wrote them, at every draw (debugging aid: follow parameters over time)
    static const std::string trace_fs_uniforms = [] {
        const char *v = std::getenv("VITA3K_TRACE_FS_UNIFORMS");
        return std::string(v ? v : "");
    }();
    if (!vertex_shader && block_num == 0 && !trace_fs_uniforms.empty() && context.record.fragment_program
        && hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).rfind(trace_fs_uniforms, 0) == 0
        && data.address() && is_valid_addr_range(mem, data.address(), data.address() + 32)) {
        const float *f = Ptr<const float>(data.address()).get(mem);
        LOG_INFO("fs {} block 0 frame {}: {} {} {} {} {} {} {} {}", trace_fs_uniforms, context.frame_timestamp,
            f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7]);
    }
    // VITA3K_TRACE_VS_UNIFORMS=<vertex shader hash prefix>: log the first 16 floats of each of its uniform blocks, as the
    // game wrote them, at every draw (debugging aid)
    static const std::string trace_vs_uniforms = [] {
        const char *v = std::getenv("VITA3K_TRACE_VS_UNIFORMS");
        return std::string(v ? v : "");
    }();
    if (vertex_shader && !trace_vs_uniforms.empty() && context.record.vertex_program
        && hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).rfind(trace_vs_uniforms, 0) == 0
        && data.address() && is_valid_addr_range(mem, data.address(), data.address() + 64)) {
        const float *f = Ptr<const float>(data.address()).get(mem);
        std::string values;
        for (int i = 0; i < 16; i++)
            values += fmt::format(" {:.4g}", f[i]);
        LOG_INFO("vs {} block {} frame {} at {} (game size {}, program size {} words):{}", trace_vs_uniforms, block_num, context.frame_timestamp,
            log_hex(data.address()), size, program->uniform_buffer_sizes.at(block_num), values);
    }
    if (offset == static_cast<std::uint32_t>(-1)) {
        return;
    }

    const uint32_t data_size_upload = std::min<uint32_t>(size, program->uniform_buffer_sizes.at(block_num) * 4);
    if (context.state.features.enable_memory_mapping) {
        // a buffer over a rendered colour surface gets the surface's image, not guest memory, which is stale
        const bool aliases_surface = context.state.surface_cache.sync_surface_for_gpu_read(data.address(), data_size_upload);
        if (context.state.mapping_method == MappingMethod::DoubleBuffer && !aliases_surface) {
            // VITA3K_UNSIZED_WINDOW=<KiB>: a buffer that declares no size (read only with memory loads) keeps that much
            // of itself in sync (debugging aid)
            static const uint32_t unsized_window = [] {
                const char *v = std::getenv("VITA3K_UNSIZED_WINDOW");
                return v ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) * 1024 : 0u;
            }();
            const uint32_t sync_size = (data_size_upload == 0 && unsized_window) ? unsized_window : data_size_upload;
            // we must always cover everything as some small part of the buffer may get changed only
            context.state.buffer_trapping.access_buffer(data.address(), sync_size, mem, false, true);
        }
        context.state.surface_cache.trace_uniform_alias(data.address(), data_size_upload, vertex_shader, block_num);

        const uint64_t buffer_address = context.state.get_matching_device_address(data.address());
        if (vertex_shader && block_num == 0 && trace_this_vertex_shader(context, mem))
            trace_values(context, mem, "vertex uniform block 0", data.address(), 16);
        if (!vertex_shader && block_num == 0 && trace_this_vertex_shader(context, mem))
            trace_values(context, mem, "fragment uniform block 0", data.address(), 4);
        if (vertex_shader) {
            context.curr_vert_ublock.set_buffer_address(block_num, buffer_address);
        } else {
            context.curr_frag_ublock.set_buffer_address(block_num, buffer_address);
        }
    } else {
        const uint32_t offset_start_upload = offset * 4;

        if (vertex_shader) {
            if (!context.vertex_uniform_storage_allocated) {
                // Allocate a region for it. Don't worry though, when the shader program is changed
                context.vertex_uniform_stream_ring_buffer.allocate(program->max_total_uniform_buffer_storage * 4);
                context.vertex_uniform_storage_allocated = true;
            }

            context.vertex_uniform_stream_ring_buffer.copy(context.prerender_cmd, data_size_upload, data.get(mem), offset_start_upload);
        } else {
            if (!context.fragment_uniform_storage_allocated) {
                // Allocate a region for it. Don't worry though, when the shader program is changed
                context.fragment_uniform_stream_ring_buffer.allocate(program->max_total_uniform_buffer_storage * 4);
                context.fragment_uniform_storage_allocated = true;
            }

            context.fragment_uniform_stream_ring_buffer.copy(context.prerender_cmd, data_size_upload, data.get(mem), offset_start_upload);
        }
    }
}

void mid_scene_flush(VKContext &context, const SceGxmNotification notification) {
    // two cases :
    // notification.addr is 0: this means that the mid scene flush must be used as a barrier in the renderpass
    // notification.addr is not 0: this means the app is waiting for this part to be finished to re-use the resources

    // Note: however, when testing, the barrier inside a pipeline does not work (or not entirely, depending on the GPU)
    // maybe because I'm writing using buffer device addresses, not sure...
    // so for the time being always restart the render pass
    // const bool restart_render_pass = notification.address.address() != 0;
    const bool restart_render_pass = true;

    if (restart_render_pass && context.in_renderpass)
        context.stop_render_pass();

    // in case there is no notification, this will happen in the render pass
    vk::MemoryBarrier barrier{
        .srcAccessMask = vk::AccessFlagBits::eShaderWrite,
        .dstAccessMask = vk::AccessFlagBits::eVertexAttributeRead,
    };
    context.render_cmd.pipelineBarrier(vk::PipelineStageFlagBits::eVertexShader, vk::PipelineStageFlagBits::eVertexInput,
        vk::DependencyFlags(), barrier, {}, {});
    gpu_trace(context, "barrier: vertex shader writes -> vertex input");

    if (restart_render_pass) {
        SceGxmNotification empty_notification = { Ptr<uint32_t>(0), 0 };
        const bool submit = notification.address.address() != 0;
        context.stop_recording(notification, empty_notification, submit);
        context.start_recording();
        context.scene_timestamp++;
    }
}

// component size and number of bytes Vulkan fetches for an attribute (mirrors PipelineCache::get_vertex_input_state)
static void get_attribute_fetch_size(const SceGxmVertexAttribute &attribute, const shader::usse::AttributeInformation &info, uint32_t &component_size, uint32_t &fetch_size) {
    uint32_t component_count = attribute.componentCount;
    if (info.regformat) {
        component_count = info.component_count;
        switch (info.gxm_type) {
        case SCE_GXM_PARAMETER_TYPE_U8:
        case SCE_GXM_PARAMETER_TYPE_S8:
        case SCE_GXM_PARAMETER_TYPE_C10:
            component_size = 1;
            break;
        case SCE_GXM_PARAMETER_TYPE_U16:
        case SCE_GXM_PARAMETER_TYPE_S16:
        case SCE_GXM_PARAMETER_TYPE_F16:
            component_size = 2;
            break;
        default:
            component_size = 4;
            break;
        }
        if (info.gxm_type == SCE_GXM_PARAMETER_TYPE_C10)
            component_count = (component_count * 10 + 7) / 8;
        if (component_count > 4)
            // matrix, fetched as an array of vec4
            component_count = align(component_count, 4);
    } else {
        component_size = gxm::attribute_format_size(attribute.format);
    }

    // rgb attributes are fetched as rgba on GPUs without rgb vertex formats
    if (component_count == 3)
        component_count = 4;
    fetch_size = component_size * component_count;
}

VertexStreamLayout get_vertex_stream_layout(const SceGxmVertexProgram &vertex_program, uint32_t stream_index) {
    const VertexProgram *vkvert = vertex_program.renderer_data.get();
    const uint32_t stride = vertex_program.streams[stream_index].stride;

    VertexStreamLayout layout;
    layout.attributes.resize(vertex_program.attributes.size());
    layout.repack = stride % 4 != 0;
    uint32_t cursor = 0;
    for (size_t i = 0; i < vertex_program.attributes.size(); i++) {
        const SceGxmVertexAttribute &attribute = vertex_program.attributes[i];
        if (attribute.streamIndex != stream_index || !vkvert->attribute_infos.contains(attribute.regIndex))
            continue;

        uint32_t component_size, fetch_size;
        get_attribute_fetch_size(attribute, vkvert->attribute_infos.at(attribute.regIndex), component_size, fetch_size);
        layout.repack |= attribute.offset % component_size != 0;
        layout.attributes[i] = { attribute.offset, cursor, fetch_size };
        cursor += align(fetch_size, 4);
    }
    // a stride of 0 (every vertex reads the same data) stays 0
    layout.stride = stride == 0 ? 0 : std::max(cursor, 4U);
    return layout;
}

// copy a vertex stream into the repacked layout, returns the new data (to be deleted by the caller)
static const uint8_t *repack_stream(const uint8_t *stream, uint32_t &size, uint32_t stride, const VertexStreamLayout &layout) {
    const uint32_t nb_vertex_input = stride == 0 ? 1 : (size + stride - 1) / stride;
    uint32_t new_size = nb_vertex_input * layout.stride;
    for (const auto &attribute : layout.attributes)
        new_size = std::max(new_size, attribute.dst_offset + attribute.size);

    uint8_t *new_data = new uint8_t[new_size]();
    for (uint32_t i = 0; i < nb_vertex_input; i++) {
        for (const auto &attribute : layout.attributes) {
            if (attribute.size == 0)
                continue;
            const uint32_t src = stride * i + attribute.src_offset;
            if (src >= size)
                continue;
            // never read past the guest stream
            memcpy(new_data + layout.stride * i + attribute.dst_offset, stream + src, std::min(attribute.size, size - src));
        }
    }

    size = new_size;
    return new_data;
}

// when needed, how many descriptor of the given size we allocate for each frame at once
static constexpr uint32_t DESCRIPTOR_PACK_SIZE = 64;

static vk::DescriptorSet retrieve_descriptor(VKContext &context, bool is_vertex, uint16_t textures_count) {
    if (textures_count == 0)
        return context.empty_set;

    VKState &state = context.state;
    FrameDescriptor &frame_descriptor = is_vertex ? state.frame().vert_descriptors[textures_count - 1] : state.frame().frag_descriptors[textures_count - 1];
    if (frame_descriptor.descriptors_idx < frame_descriptor.sets.size())
        return frame_descriptor.sets[frame_descriptor.descriptors_idx++];

    // we have no more frame descriptor available, create a bunch of new one for this specific layout
    vk::DescriptorPoolSize pool_size{
        .type = vk::DescriptorType::eCombinedImageSampler,
        .descriptorCount = textures_count * DESCRIPTOR_PACK_SIZE * MAX_FRAMES_RENDERING
    };

    vk::DescriptorPoolCreateInfo descriptor_pool_info{
        .maxSets = DESCRIPTOR_PACK_SIZE * MAX_FRAMES_RENDERING
    };
    descriptor_pool_info.setPoolSizes(pool_size);

    vk::DescriptorPool descriptor_pool = state.device.createDescriptorPool(descriptor_pool_info);
    state.frame_descriptor_pools.push_back(descriptor_pool);

    // allocate all the descriptor sets
    const vk::DescriptorSetLayout set_layout = is_vertex ? state.pipeline_cache.vertex_textures_layout[textures_count] : state.pipeline_cache.fragment_textures_layout[textures_count];
    std::vector<vk::DescriptorSetLayout> layouts(DESCRIPTOR_PACK_SIZE * MAX_FRAMES_RENDERING, set_layout);
    vk::DescriptorSetAllocateInfo descr_set_info{
        .descriptorPool = descriptor_pool
    };
    descr_set_info.setSetLayouts(layouts);
    auto descriptor_sets = state.device.allocateDescriptorSets(descr_set_info);

    // distribute them among all frames
    for (int frame_idx = 0; frame_idx < MAX_FRAMES_RENDERING; frame_idx++) {
        FrameObject &frame_object = state.frames[frame_idx];
        FrameDescriptor &frame_descr = is_vertex ? frame_object.vert_descriptors[textures_count - 1] : frame_object.frag_descriptors[textures_count - 1];

        // insert DESCRIPTOR_PACK_SIZE in each frame descriptor
        auto descr_it = descriptor_sets.begin() + frame_idx * DESCRIPTOR_PACK_SIZE;
        frame_descr.sets.insert(frame_descr.sets.end(), descr_it, descr_it + DESCRIPTOR_PACK_SIZE);
    }

    return frame_descriptor.sets[frame_descriptor.descriptors_idx++];
}

static void draw_bind_descriptors(VKContext &context, MemState &mem) {
    VKState &state = context.state;

    std::array<vk::DescriptorSet, 4> descriptors;
    descriptors[0] = context.global_set;
    descriptors[1] = context.rendertarget_set;

    const uint16_t vertex_textures_count = context.record.vertex_program.get(mem)->renderer_data->texture_count;
    const uint16_t fragment_texture_count = context.record.fragment_program.get(mem)->renderer_data->texture_count;

    vk::PipelineLayout pipeline_layout = state.pipeline_cache.pipeline_layouts[vertex_textures_count][fragment_texture_count];

    // try to use last descriptor if it still matches
    bool need_vert_descr = (vertex_textures_count != context.last_vert_texture_count);
    bool need_frag_descr = (fragment_texture_count != context.last_frag_texture_count);

    context.last_vert_texture_count = vertex_textures_count;
    context.last_frag_texture_count = fragment_texture_count;

    {
        if (need_vert_descr) {
            context.last_vert_texture_descriptor = retrieve_descriptor(context, true, vertex_textures_count);
        }
        descriptors[2] = context.last_vert_texture_descriptor;

        if (need_frag_descr) {
            context.last_frag_texture_descriptor = retrieve_descriptor(context, false, fragment_texture_count);
        }
        descriptors[3] = context.last_frag_texture_descriptor;
    }

    // bind textures
    std::array<vk::WriteDescriptorSet, 16> write_descrs;
    // some default sampler in case a slot has never been set and we read a slot with higher idx
    vk::DescriptorImageInfo default_image_info{
        .sampler = context.state.default_image.sampler,
        .imageView = context.state.default_image.view,
        .imageLayout = vk::ImageLayout::eGeneral
    };

    // vertex
    if (need_vert_descr) {
        for (uint32_t i = 0; i < vertex_textures_count; i++) {
            write_descrs[i] = vk::WriteDescriptorSet{
                .dstSet = descriptors[2],
                .dstBinding = i,
                .dstArrayElement = 0,
                .descriptorType = vk::DescriptorType::eCombinedImageSampler,
            };
            write_descrs[i].setImageInfo(context.vertex_textures[i].sampler ? context.vertex_textures[i] : default_image_info);
        }
        state.device.updateDescriptorSets(vertex_textures_count, write_descrs.data(), 0, nullptr);
    }

    // fragment
    if (need_frag_descr) {
        for (uint32_t i = 0; i < fragment_texture_count; i++) {
            write_descrs[i] = vk::WriteDescriptorSet{
                .dstSet = descriptors[3],
                .dstBinding = i,
                .dstArrayElement = 0,
                .descriptorType = vk::DescriptorType::eCombinedImageSampler,
            };
            write_descrs[i].setImageInfo(context.fragment_textures[i].sampler ? context.fragment_textures[i] : default_image_info);
        }
        state.device.updateDescriptorSets(fragment_texture_count, write_descrs.data(), 0, nullptr);
    }

    const uint32_t dynamic_offset_count = state.features.enable_memory_mapping ? 2U : 4U;
    const uint32_t dynamic_offsets[] = {
        // GXMRenderVertUniformBlock
        context.vertex_info_uniform_buffer.data_offset,
        // GXMRenderFragUniformBlock
        context.fragment_info_uniform_buffer.data_offset,
        // vertex ssbo
        context.vertex_uniform_stream_ring_buffer.data_offset,
        // fragment ssbo
        context.fragment_uniform_stream_ring_buffer.data_offset
    };

    context.render_cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline_layout, 0,
        descriptors.size(), descriptors.data(), dynamic_offset_count, dynamic_offsets);
}

// vertex count is only used with double buffer mapping
static void bind_vertex_streams(VKContext &context, MemState &mem, uint32_t instance_count, uint32_t max_index) {
    GxmRecordState &state = context.record;
    const SceGxmVertexProgram &vertex_program = *state.vertex_program.get(mem);
    VertexProgram *vkvert = vertex_program.renderer_data.get();

    int max_stream_idx = -1;

    for (const SceGxmVertexAttribute &attribute : vertex_program.attributes) {
        if (!vkvert->attribute_infos.contains(attribute.regIndex))
            continue;
        max_stream_idx = std::max<int>(max_stream_idx, attribute.streamIndex);
    }
    max_stream_idx++;

    if (context.state.mapping_method == MappingMethod::DoubleBuffer) {
        for (int i = 0; i < max_stream_idx; i++)
            state.vertex_streams[i].size = 0;

        // same as in SceGxm.cpp
        for (const SceGxmVertexAttribute &attribute : vertex_program.attributes) {
            const SceGxmAttributeFormat attribute_format = static_cast<SceGxmAttributeFormat>(attribute.format);
            const size_t attribute_size = gxm::attribute_format_size(attribute_format) * attribute.componentCount;
            const SceGxmVertexStream &stream = vertex_program.streams[attribute.streamIndex];
            const SceGxmIndexSource index_source = static_cast<SceGxmIndexSource>(stream.indexSource);
            const size_t data_passed_length = gxm::is_stream_instancing(index_source) ? ((instance_count - 1) * stream.stride) : (max_index * stream.stride);
            const size_t data_length = attribute.offset + data_passed_length + attribute_size;
            state.vertex_streams[attribute.streamIndex].size = std::max<size_t>(state.vertex_streams[attribute.streamIndex].size, data_length);
        }

        for (int i = 0; i < max_stream_idx; i++) {
            if (state.vertex_streams[i].data)
                // on the PS Vita, shader stores are used most of the time to write to a vertex buffer
                context.state.buffer_trapping.access_buffer(state.vertex_streams[i].data.address(), static_cast<uint32_t>(state.vertex_streams[i].size), mem, context.state.has_shader_store);
        }
    }

    if (max_stream_idx == 0)
        return;

    if (trace_this_vertex_shader(context, mem)) {
        static int logged = 0;
        if (logged++ < 3) {
            for (const SceGxmVertexAttribute &attribute : vertex_program.attributes) {
                const SceGxmVertexStream &stream = vertex_program.streams[attribute.streamIndex];
                LOG_INFO("traced vertex shader: attribute reg {} stream {} format {} x{} offset {}; stream stride {} index source {} repack {} (in shader: {})",
                    attribute.regIndex, attribute.streamIndex, static_cast<int>(attribute.format), static_cast<int>(attribute.componentCount), attribute.offset,
                    stream.stride, static_cast<int>(stream.indexSource), get_vertex_stream_layout(vertex_program, attribute.streamIndex).repack,
                    vkvert->attribute_infos.contains(attribute.regIndex));
            }
        }
    }

    for (int i = 0; i < max_stream_idx; i++) {
        if (state.vertex_streams[i].data) {
            // a stream that Vulkan cannot fetch in place is repacked, so it cannot stay mapped
            const VertexStreamLayout layout = get_vertex_stream_layout(vertex_program, i);
            if (context.state.features.enable_memory_mapping && !layout.repack) {
                auto [buffer, offset] = context.state.get_matching_mapping(state.vertex_streams[i].data.cast<void>());

                context.vertex_stream_offsets[i] = offset;
                context.vertex_stream_buffers[i] = buffer;
            } else {
                // with memory mapping the ring buffer is only needed for repacked streams
                if (!context.vertex_stream_ring_buffer.handle())
                    context.vertex_stream_ring_buffer.create();

                const uint8_t *stream = state.vertex_streams[i].data.get(mem);
                uint32_t stream_size = state.vertex_streams[i].size;
                if (layout.repack)
                    stream = repack_stream(stream, stream_size, vertex_program.streams[i].stride, layout);

                context.vertex_stream_ring_buffer.allocate(context.prerender_cmd, stream_size, stream);
                context.vertex_stream_offsets[i] = context.vertex_stream_ring_buffer.data_offset;
                context.vertex_stream_buffers[i] = context.vertex_stream_ring_buffer.handle();

                if (layout.repack)
                    delete[] stream;
            }

            if (trace_this_vertex_shader(context, mem)) {
                trace_values(context, mem, fmt::format("vertex stream {}", i).c_str(), state.vertex_streams[i].data.address(), 12);
                const Address stream = state.vertex_streams[i].data.address();
                if (i == 1 && stream && is_valid_addr_range(mem, stream, stream + 4))
                    traced_object_id = *Ptr<uint32_t>(stream).get(mem);
            }
            state.vertex_streams[i].data = nullptr;
            state.vertex_streams[i].size = 0;
        }
    }

    context.render_cmd.bindVertexBuffers(0, max_stream_idx, context.vertex_stream_buffers, context.vertex_stream_offsets);
}

void draw(VKContext &context, SceGxmPrimitiveType type, SceGxmIndexFormat format,
    Ptr<void> indices, size_t count, uint32_t instance_count, MemState &mem, const Config &config) {
    void *indices_ptr = indices.get(mem);

    context.check_for_macroblock_change(true);

    if (!context.in_renderpass)
        context.start_render_pass();

    // when we do multiple render pass for one scene (shader interlock or slow macroblock),
    // we need to always load the depth-stencil after the first draw
    if (context.is_first_scene_draw && (context.state.features.support_shader_interlock || context.state.features.fetch_from_copy || context.ignore_macroblock)) {
        // update the render pass to load and store the depth and stencil
        context.current_render_pass = context.state.pipeline_cache.retrieve_render_pass(context.current_color_format, true, true, !context.record.color_surface.data);
        context.is_first_scene_draw = false;
    }

    const SceGxmFragmentProgram &gxm_fragment_program = *context.record.fragment_program.get(mem);
    const SceGxmProgram &fragment_program_gxp = *gxm_fragment_program.program.get(mem);
    // the draw reads the framebuffer (not when the program's blend is left to the fixed-function blender)
    const bool reads_fb = reads_framebuffer(fragment_program_gxp, *gxm_fragment_program.renderer_data);
    // FeatureState::fetch_from_copy: the draw reads the colour surface from a copy made now, so particles that overlap
    // within one draw each blend with the surface as it was before the draw (they don't add up). Debugging aid:
    // VITA3K_FB_FETCH_PARTS=<n> draws a triangle list in up to n parts of whole quads with a copy before each (closer,
    // slower: a copy per part; 16 parts cost about a third of the frame rate on an Adreno 740)
    static const uint32_t fetch_parts = [] {
        const char *v = std::getenv("VITA3K_FB_FETCH_PARTS");
        return v ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) : 0u;
    }();
    const bool fetch_copy = context.state.features.fetch_from_copy && reads_fb;
    uint32_t part_indices = 0;
    if (fetch_copy && fetch_parts > 1 && type == SCE_GXM_PRIMITIVE_TRIANGLES && instance_count == 1)
        part_indices = ((static_cast<uint32_t>(count) / 6 + fetch_parts - 1) / fetch_parts) * 6;
    const bool split_draw = part_indices > 0 && count > part_indices;
    // the pixels the draw can touch: its scissor (copy_for_fetch clamps it to the surface). VITA3K_FB_FETCH_WHOLE=1: the
    // whole surface (debugging aid)
    static const bool fetch_whole = [] {
        const char *v = std::getenv("VITA3K_FB_FETCH_WHOLE");
        return v && v[0] == '1';
    }();
    const vk::Rect2D fetch_rect = fetch_whole ? vk::Rect2D{ { 0, 0 }, { context.current_color_base_image->width, context.current_color_base_image->height } }
                                              : context.scissor;
    if (fetch_copy) {
        // each program read from a copy, once (the ones whose blend the fixed-function blender couldn't take)
        static std::set<Sha256Hash> copy_logged;
        if (copy_logged.insert(gxm_fragment_program.renderer_data->hash).second)
            LOG_INFO("Framebuffer read from a copy by fragment program {}", hex_string(gxm_fragment_program.renderer_data->hash).substr(0, 16));
        context.copy_for_fetch(fetch_rect);
    } else if (context.state.features.direct_fragcolor && reads_fb) {
        // the fragment shader is using programmable blending with a subpass input
        vk::ImageMemoryBarrier barrier{
            .srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
            .dstAccessMask = vk::AccessFlagBits::eInputAttachmentRead,
            .oldLayout = vk::ImageLayout::eGeneral,
            .newLayout = vk::ImageLayout::eGeneral,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = context.current_color_base_image->image,
            .subresourceRange = vkutil::color_subresource_range
        };
        context.render_cmd.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::PipelineStageFlagBits::eFragmentShader,
            vk::DependencyFlagBits::eByRegion, {}, {}, barrier);
        gpu_trace(context, "barrier: colour attachment -> fragment shader (framebuffer fetch)");
    } else if (context.state.features.support_shader_interlock
        && reads_fb != context.last_draw_was_framebuffer_fetch) {
        // restart the render pass to act as a barrier
        context.render_cmd.endRenderPass();
        gpu_trace(context, "end render pass (interlock switch)");
        // the render pass dependencies alone don't order the shader interlock pass's storage-image reads and
        // writes against the colour attachment accesses of the pass before or after it on AMD: a glyph's shadow
        // in Killzone Mercenary's subtitle font came out damaged in 8x8 blocks (dark specks on the subtitles)
        const vk::MemoryBarrier interlock_barrier{
            .srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eShaderWrite,
            .dstAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eColorAttachmentRead
                | vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eInputAttachmentRead
        };
        context.render_cmd.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eFragmentShader,
            vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::DependencyFlags(), interlock_barrier, {}, {});

        if (reads_fb) {
            context.curr_renderpass_info.framebuffer = context.current_shader_interlock_framebuffer;
            context.curr_renderpass_info.renderPass = context.current_shader_interlock_pass;
        } else {
            context.curr_renderpass_info.framebuffer = context.current_framebuffer;
            context.curr_renderpass_info.renderPass = context.current_render_pass;
        }

        context.render_cmd.beginRenderPass(context.curr_renderpass_info, vk::SubpassContents::eInline);
        gpu_trace(context, "begin render pass (interlock switch)");
        context.last_draw_was_framebuffer_fetch = reads_fb;
    }

    // VITA3K_NO_OCCLUSION_QUERIES=1: begin no occlusion query (to find whether queries hang the GPU);
    // the game then reads no visibility results
    static const bool no_occlusion_queries = [] {
        const char *v = std::getenv("VITA3K_NO_OCCLUSION_QUERIES");
        return v && v[0] == '1';
    }();
    if (!no_occlusion_queries && context.current_visibility_buffer != nullptr && context.current_query_idx != -1 && !context.is_in_query) {
        if (context.current_visibility_buffer->queries_used[context.current_query_idx]) {
            LOG_WARN_ONCE("Visibility buffer entry is used more than once in a scene");
            // still let this happen, this is a validation error but I think most GPUs should be fine with it
        }
        context.current_visibility_buffer->queries_used[context.current_query_idx] = true;
        if (context.current_visibility_buffer->max_used_idx == -1)
            context.visibility_buffers_used.push_back(context.current_visibility_buffer);
        context.current_visibility_buffer->max_used_idx = std::max(context.current_visibility_buffer->max_used_idx, context.current_query_idx);

        context.visibility_max_used_idx = std::max(context.visibility_max_used_idx, context.current_query_idx);

        const vk::QueryControlFlags control_flags = (context.is_query_op_increment && context.state.physical_device_features.occlusionQueryPrecise) ? vk::QueryControlFlagBits::ePrecise : vk::QueryControlFlags();
        context.render_cmd.beginQuery(context.current_visibility_buffer->query_pool, context.current_query_idx, control_flags);
        gpu_trace(context, fmt::format("begin query {} (buffer {})", context.current_query_idx, log_hex(context.current_visibility_buffer->address)));
        // VITA3K_TRACE_QUERIES=1: the queries begun in two frames of every 600 (debugging aid)
        static const bool trace_queries = [] {
            const char *v = std::getenv("VITA3K_TRACE_QUERIES");
            return v && v[0] == '1';
        }();
        if (trace_queries && context.frame_timestamp % 600 < 2)
            LOG_INFO("frame {} scene {} target {:x} {}x{}: query {} in {} ({}), first draw {} indices vs {} fs {}", context.frame_timestamp,
                context.scene_timestamp, context.record.color_surface.data.address(), context.render_target->width, context.render_target->height,
                context.current_query_idx, log_hex(context.current_visibility_buffer->address), context.is_query_op_increment ? "increment" : "set",
                count, hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).substr(0, 16),
                hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).substr(0, 16));
        if (trace_queries && context.frame_timestamp % 600 < 2) {
            const GxmRecordState &r = context.record;
            LOG_INFO("  state: cull {} two-sided {} depth func {}/{} write {}/{} fragment program {}/{} polygon {}/{} viewport {}x{} at {},{} depth {}-{} scissor {}x{} at {},{}",
                static_cast<int>(r.cull_mode), static_cast<int>(r.two_sided), static_cast<int>(r.front_depth_func), static_cast<int>(r.back_depth_func),
                static_cast<int>(r.front_depth_write_mode), static_cast<int>(r.back_depth_write_mode), static_cast<int>(r.front_side_fragment_program_mode),
                static_cast<int>(r.back_side_fragment_program_mode), static_cast<int>(r.front_polygon_mode), static_cast<int>(r.back_polygon_mode),
                context.viewport.width, context.viewport.height, context.viewport.x, context.viewport.y, context.viewport.minDepth, context.viewport.maxDepth,
                context.scissor.extent.width, context.scissor.extent.height, context.scissor.offset.x, context.scissor.offset.y);
        }
        context.is_in_query = true;
    }

    // VITA3K_QUERY_NO_CULL=1: draws inside an occlusion query are not culled (debugging aid)
    static const bool query_no_cull = [] {
        const char *v = std::getenv("VITA3K_QUERY_NO_CULL");
        return v && v[0] == '1';
    }();
    const bool uncull = query_no_cull && context.is_in_query && context.record.cull_mode != SCE_GXM_CULL_NONE;
    const SceGxmCullMode saved_cull_mode = context.record.cull_mode;
    if (uncull) {
        context.record.cull_mode = SCE_GXM_CULL_NONE;
        context.refresh_pipeline = true;
    }
    // VITA3K_NO_DEPTH_TEST_TARGET=<colour surface address in hex>: draws into it pass the depth test always (debugging aid)
    static const Address no_depth_target = [] {
        const char *v = std::getenv("VITA3K_NO_DEPTH_TEST_TARGET");
        return v ? static_cast<Address>(std::strtoul(v, nullptr, 16)) : 0;
    }();
    const bool no_depth = no_depth_target && context.record.color_surface.data.address() == no_depth_target
        && (context.record.front_depth_func != SCE_GXM_DEPTH_FUNC_ALWAYS || context.record.back_depth_func != SCE_GXM_DEPTH_FUNC_ALWAYS);
    const SceGxmDepthFunc saved_front_depth = context.record.front_depth_func;
    const SceGxmDepthFunc saved_back_depth = context.record.back_depth_func;
    if (no_depth) {
        context.record.front_depth_func = SCE_GXM_DEPTH_FUNC_ALWAYS;
        context.record.back_depth_func = SCE_GXM_DEPTH_FUNC_ALWAYS;
        context.refresh_pipeline = true;
    }

    // do we need to check for a pipeline change?
    if (context.refresh_pipeline || type != context.last_primitive) {
        context.refresh_pipeline = false;
        context.last_primitive = type;

        // We don't want to defer cases where we draw a whole quad over the screen as these draws could be necessary
        // to be able to see anything
        bool can_be_whole_quad = instance_count == 1 && count <= 6;
        vk::Pipeline new_pipeline = context.state.pipeline_cache.retrieve_pipeline(context, type, !can_be_whole_quad, mem);
        if (uncull) {
            // the next draw outside the query gets its own pipeline again
            context.record.cull_mode = saved_cull_mode;
            context.refresh_pipeline = true;
        }
        if (no_depth) {
            context.record.front_depth_func = saved_front_depth;
            context.record.back_depth_func = saved_back_depth;
            context.refresh_pipeline = true;
        }

        if (new_pipeline != context.current_pipeline) {
            context.current_pipeline = new_pipeline;

            if (new_pipeline != nullptr)
                context.render_cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, context.current_pipeline);
        }
    }

    // can happen with asynchronous pipeline compilation
    if (context.current_pipeline == nullptr)
        return;

    if (config.log_active_shaders) {
        const std::string hash_text_f = hex_string(context.record.fragment_program.get(mem)->renderer_data->hash);
        const std::string hash_text_v = hex_string(context.record.vertex_program.get(mem)->renderer_data->hash);

        LOG_DEBUG("\nVertex  : {}\nFragment: {}", hash_text_v, hash_text_f);
        LOG_DEBUG("Vertex default uniform buffer: {}\n", spdlog::to_hex(context.ubo_data[0], 16));
        LOG_DEBUG("Fragment default uniform buffer: {}\n", spdlog::to_hex(context.ubo_data[SCE_GXM_REAL_MAX_UNIFORM_BUFFER], 16));
    }

    const bool use_memory_mapping = context.state.features.enable_memory_mapping;

    // update uniforms if needed
    // first update the buffer and texture count
    auto &vert_render_data = context.record.vertex_program.get(mem)->renderer_data;
    auto &frag_render_data = context.record.fragment_program.get(mem)->renderer_data;

    if (use_memory_mapping) {
        context.curr_vert_ublock.set_buffer_count(vert_render_data->buffer_count);
        context.curr_frag_ublock.set_buffer_count(frag_render_data->buffer_count);
    }

    if (context.state.features.use_texture_viewport) {
        context.curr_vert_ublock.set_texture_count(vert_render_data->texture_count);
        context.curr_frag_ublock.set_texture_count(frag_render_data->texture_count);
    }

    auto &vert_ublock = context.curr_vert_ublock.base_block;
    vert_ublock.viewport_flip = context.record.viewport_flip;
    vert_ublock.viewport_flag = (context.record.viewport_flat) ? 0.0f : 1.0f;
    vert_ublock.z_offset = context.record.z_offset;
    vert_ublock.z_scale = context.record.z_scale;
    vert_ublock.screen_width = context.render_target->width / context.state.res_multiplier;
    vert_ublock.screen_height = context.render_target->height / context.state.res_multiplier;

    if (context.curr_vert_ublock.changed || memcmp(&context.prev_vert_ublock, &vert_ublock, sizeof(vert_ublock)) != 0) {
        // TODO: this intermediate step can be avoided
        context.curr_vert_ublock.copy_to(context.shader_info_temp);
        context.vertex_info_uniform_buffer.allocate(context.prerender_cmd, context.curr_vert_ublock.get_size(), context.shader_info_temp);
        memcpy(&context.prev_vert_ublock, &vert_ublock, sizeof(vert_ublock));
    }

    auto &frag_ublock = context.curr_frag_ublock.base_block;
    frag_ublock.writing_mask = context.record.writing_mask;
    frag_ublock.res_multiplier = context.state.res_multiplier;
    const bool has_msaa = context.render_target->multisample_mode;
    const bool has_downscale = context.record.color_surface.downscale;
    if (has_msaa && !has_downscale)
        frag_ublock.res_multiplier *= 2;
    else if (!has_msaa && has_downscale)
        frag_ublock.res_multiplier /= 2;

    if (context.curr_frag_ublock.changed || memcmp(&context.prev_frag_ublock, &frag_ublock, sizeof(frag_ublock)) != 0) {
        // TODO: this intermediate step can be avoided
        context.curr_frag_ublock.copy_to(context.shader_info_temp);
        context.fragment_info_uniform_buffer.allocate(context.prerender_cmd, context.curr_frag_ublock.get_size(), context.shader_info_temp);
        memcpy(&context.prev_frag_ublock, &frag_ublock, sizeof(frag_ublock));
    }

    // create, update and bind descriptors (uniforms and textures)
    draw_bind_descriptors(context, mem);

    // Upload index data.
    vk::IndexType index_type = (format == SCE_GXM_INDEX_FORMAT_U16) ? vk::IndexType::eUint16 : vk::IndexType::eUint32;
    const size_t index_size = (format == SCE_GXM_INDEX_FORMAT_U16) ? 2 : 4;

    uint32_t max_index = 0;
    if (use_memory_mapping) {
        auto [buffer, offset] = context.state.get_matching_mapping(indices);
        if (context.state.mapping_method == MappingMethod::DoubleBuffer) {
            TrappedBuffer *trapped_buffer = context.state.buffer_trapping.access_buffer(indices.address(), count * index_size, mem);
            if (trapped_buffer->extra == ~0) {
                // store the max element in extra
                if (format == SCE_GXM_INDEX_FORMAT_U16) {
                    uint16_t *data = indices.cast<uint16_t>().get(mem);
                    trapped_buffer->extra = *std::max_element(&data[0], &data[count]);
                } else {
                    uint32_t *data = indices.cast<uint32_t>().get(mem);
                    trapped_buffer->extra = *std::max_element(&data[0], &data[count]);
                }
            }
            max_index = trapped_buffer->extra;
        }
        context.render_cmd.bindIndexBuffer(buffer, offset, index_type);
    } else {
        const size_t index_buffer_size = index_size * count;
        context.index_stream_ring_buffer.allocate(context.prerender_cmd, index_buffer_size, indices_ptr);
        context.render_cmd.bindIndexBuffer(context.index_stream_ring_buffer.handle(), context.index_stream_ring_buffer.data_offset, index_type);
    }

    // The stream pointers are consumed by bind_vertex_streams. Give the
    // frontend a bounded view of the indexed batch while still valid.
    float aspect = game_aspect::scene;
    const uint8_t *adjusted_quad = nullptr;
    bool crop_snapshot = false;
    bool fit_ui = false;
    float anchor_x = 0.5f, anchor_y = 0.5f;
    const bool effect_candidate = game_aspect::screen_framing && max_index == 3 && (count == 4 || count == 6);
    const bool snapshot_candidate = !aspect && game_aspect::is_snapshot && game_aspect::snapshot_aspect > 16.f / 9.f && max_index == 3;
    if (game_aspect::is_ui && game_aspect::framing != game_aspect::Framing::Fitted
        && (aspect > 0.f || effect_candidate || snapshot_candidate || game_aspect::framing == game_aspect::Framing::Expanded)) {
        const auto &program = *context.record.vertex_program.get(mem);
        const auto stream = context.record.vertex_streams[0].data;
        const uint32_t stride = program.streams.empty() ? 0 : program.streams[0].stride;
        const uint8_t *data = nullptr;
        const uint32_t vertices = max_index + 1;
        // A quad may be a strip or two indexed triangles. Glyph batches
        // also use a second pass with one index per vertex.
        if (stream && max_index < 16384 && (stride == 24 || stride == 32)
            && vertices % 4 == 0 && (count == vertices || count == vertices * 3 / 2)) {
            const uint32_t bytes = vertices * stride;
            if (stream.address() <= UINT32_MAX - bytes && is_valid_addr_range(mem, stream.address(), stream.address() + bytes))
                data = stream.get(mem);
        }
        const auto *hash = program.renderer_data->hash.data();
        if (effect_candidate && data && game_aspect::framing == game_aspect::Framing::Camera)
            game_aspect::framing = game_aspect::screen_framing(hash, data, stride);
        // A camera may initialize midway through the burst. Its first
        // draws precede the rotating sprites that identify this frame.
        // Keep those layers together without carrying over presentation.
        if (aspect > 0.f && !game_aspect::loading_before_camera && game_aspect::framing == game_aspect::Framing::Camera)
            fit_ui = game_aspect::is_ui(hash, stride == 24 ? data : nullptr, vertices);
        if (fit_ui && data && game_aspect::hud_anchor &&
            game_aspect::hud_anchor(data, vertices, stride, aspect, anchor_x, anchor_y)
            && stride == 24 && vertices == 4 && !get_vertex_stream_layout(program, 0).repack) {
            adjusted_quad = data;
            fit_ui = false;
        }
        if (snapshot_candidate && stride == 24 && data && game_aspect::framing == game_aspect::Framing::Camera
            && game_aspect::is_snapshot(context.record.fragment_program_hash.data(), data)
            && !get_vertex_stream_layout(program, 0).repack) {
            game_aspect::drew_snapshot = true;
            crop_snapshot = true;
            adjusted_quad = data;
        }
        if (game_aspect::framing == game_aspect::Framing::Expanded && stride == 24 && data) {
            if (!aspect)
                aspect = game_aspect::drawable.load();
            fit_ui = aspect > 0.f && game_aspect::is_ui(hash, data, vertices);
        }
    }

    // bind the vertex streams
    bind_vertex_streams(context, mem, instance_count, max_index);
    if (adjusted_quad) {
        // Fit overhanging art before GPU clipping, or crop a captured
        // image in texture space. Never write into the guest stream.
        uint8_t quad[4 * 24];
        std::memcpy(quad, adjusted_quad, sizeof(quad));
        const float center = crop_snapshot ? 0.5f : 480.f;
        const float scale = (960.f / 544.f) / (crop_snapshot ? game_aspect::snapshot_aspect : aspect);
        for (unsigned i = 0; i < 4; ++i) {
            auto *coordinate = quad + i * 24 + (crop_snapshot ? 16 : 0);
            float x;
            std::memcpy(&x, coordinate, sizeof(x));
            x = center + (x - center) * scale;
            std::memcpy(coordinate, &x, sizeof(x));
        }
        auto &ring = context.vertex_stream_ring_buffer;
        if (!ring.handle())
            ring.create();
        ring.allocate(context.prerender_cmd, sizeof(quad), quad);
        const auto buffer = ring.handle();
        const vk::DeviceSize offset = ring.data_offset;
        context.render_cmd.bindVertexBuffers(0, 1, &buffer, &offset);
    }

    // VITA3K_SKIP_VERTEX_SHADERS=<hash prefix>,...: don't draw with these vertex shaders (to find which
    // draws hang the GPU); the draw is still prepared and traced
    // VITA3K_SKIP_FRAGMENT_SHADERS likewise, by fragment shader
    static const auto parse_hash_list = [](const char *name) {
        std::vector<std::string> out;
        if (const char *v = std::getenv(name)) {
            std::string all = v;
            for (size_t start = 0; start <= all.size();) {
                const size_t end = std::min(all.find(',', start), all.size());
                if (end > start)
                    out.push_back(all.substr(start, end - start));
                start = end + 1;
            }
        }
        return out;
    };
    // VITA3K_TRACE_TARGET=<colour surface address in hex>: log (once each) the shader pairs and scissors drawing into it
    static const std::string trace_target = [] {
        const char *v = std::getenv("VITA3K_TRACE_TARGET");
        return std::string(v ? v : "");
    }();
    if (!trace_target.empty() && fmt::format("{:x}", context.record.color_surface.data.address()) == trace_target) {
        static std::set<std::string> seen;
        const std::string key = fmt::format("vs {} fs {} scissor {}x{} at {},{}", hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).substr(0, 16),
            hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).substr(0, 16), context.scissor.extent.width,
            context.scissor.extent.height, context.scissor.offset.x, context.scissor.offset.y);
        if (seen.insert(key).second)
            LOG_INFO("target {} drawn by {}, frame {}", trace_target, key, context.frame_timestamp);
    }
    // VITA3K_TRACE_FS_TARGETS=<fragment shader hash prefix>: log (once each) the colour and depth surfaces it draws into
    static const std::string trace_fs_targets = [] {
        const char *v = std::getenv("VITA3K_TRACE_FS_TARGETS");
        return std::string(v ? v : "");
    }();
    if (!trace_fs_targets.empty() && context.record.fragment_program
        && hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).rfind(trace_fs_targets, 0) == 0) {
        static std::set<std::string> seen;
        const std::string key = fmt::format("colour {:x} depth {:x} vs {}", context.record.color_surface.data.address(),
            context.record.depth_stencil_surface.depth_data.address(),
            hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).substr(0, 16));
        if (seen.insert(key).second)
            LOG_INFO("fs {} draws into {}, frame {}", trace_fs_targets, key, context.frame_timestamp);
    }
    static const std::vector<std::string> skip_fragment_shaders = parse_hash_list("VITA3K_SKIP_FRAGMENT_SHADERS");
    // VITA3K_SKIP_SHADER_PAIRS=<vertex prefix>:<fragment prefix>,...: only draws with both
    static const std::vector<std::string> skip_shader_pairs = parse_hash_list("VITA3K_SKIP_SHADER_PAIRS");
    // VITA3K_SKIP_TRIGGER=1: the skips above apply only while the file skip.on exists in the working folder
    // (checked once a frame)
    static const bool skip_trigger = [] {
        const char *v = std::getenv("VITA3K_SKIP_TRIGGER");
        return v && v[0] == '1';
    }();
    static uint64_t skip_checked_frame = ~0ull;
    static bool skip_now = true;
    if (skip_trigger && skip_checked_frame != context.frame_timestamp) {
        skip_checked_frame = context.frame_timestamp;
        const bool was = skip_now;
        skip_now = std::filesystem::exists("skip.on");
        if (skip_now != was)
            LOG_INFO("skip trigger {} at frame {}", skip_now ? "on" : "off", context.frame_timestamp);
    }
    // VITA3K_WATCH=<hex address>:<hex size>[,...]: from frame 1800 on, log the first read and the first write of each
    // range by anything outside the GPU (the game's CPU code, HLE, the renderer's uploads), then stop watching it
    static bool watch_armed = false;
    if (!watch_armed && context.frame_timestamp >= 1800) {
        watch_armed = true;
        if (const char *v = std::getenv("VITA3K_WATCH")) {
            std::string list = v;
            for (size_t start = 0; start < list.size();) {
                const size_t end = std::min(list.find(',', start), list.size());
                const std::string item = list.substr(start, end - start);
                start = end + 1;
                const size_t colon = item.find(':');
                if (colon == std::string::npos)
                    continue;
                const Address watched = static_cast<Address>(std::strtoul(item.c_str(), nullptr, 16));
                const uint32_t watched_size = static_cast<uint32_t>(std::strtoul(item.c_str() + colon + 1, nullptr, 16));
                const uint64_t armed_frame = context.frame_timestamp;
                add_protect(mem, watched, watched_size, MemPerm::None, [watched, armed_frame, &context](Address at, bool write) {
                    LOG_INFO("watch {}: first {} at {} (+{:#x}), frame {} (armed at {})", log_hex(watched), write ? "WRITE" : "read", log_hex(at),
                        at - watched, context.frame_timestamp, armed_frame);
                    return true;
                });
                LOG_INFO("watching {} ({:#x} bytes) from frame {}", log_hex(watched), watched_size, armed_frame);
            }
        }
    }
    // VITA3K_TRACE_FS_FIRST=1: log each fragment shader the first time it draws, with its frame and target
    static const bool trace_fs_first = [] {
        const char *v = std::getenv("VITA3K_TRACE_FS_FIRST");
        return v && v[0] == '1';
    }();
    if (trace_fs_first) {
        static std::set<std::string> seen;
        const std::string fs = hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).substr(0, 16);
        if (seen.insert(fs).second)
            LOG_INFO("fs first drawn: {} into {:x} {}x{} at frame {}", fs, context.record.color_surface.data.address(),
                context.render_target->width, context.render_target->height, context.frame_timestamp);
    }
    const bool skips_active = !skip_trigger || skip_now;
    if (skips_active && !skip_shader_pairs.empty()) {
        const std::string vs = hex_string(context.record.vertex_program.get(mem)->renderer_data->hash);
        const std::string fs = hex_string(context.record.fragment_program.get(mem)->renderer_data->hash);
        for (const auto &pair : skip_shader_pairs) {
            const size_t colon = pair.find(':');
            if (colon == std::string::npos)
                continue;
            if (vs.rfind(pair.substr(0, colon), 0) == 0 && fs.rfind(pair.substr(colon + 1), 0) == 0) {
                gpu_trace(context, fmt::format("skipped draw {} indices  vs {}  fs {}", count, vs.substr(0, 16), fs.substr(0, 16)));
                return;
            }
        }
    }
    if (skips_active && !skip_fragment_shaders.empty()) {
        const std::string fs = hex_string(context.record.fragment_program.get(mem)->renderer_data->hash);
        for (const auto &prefix : skip_fragment_shaders) {
            if (fs.rfind(prefix, 0) == 0) {
                gpu_trace(context, fmt::format("skipped draw {} indices  fs {}", count, fs.substr(0, 16)));
                return;
            }
        }
    }
    static const std::vector<std::string> skip_vertex_shaders = [] {
        std::vector<std::string> out;
        if (const char *v = std::getenv("VITA3K_SKIP_VERTEX_SHADERS")) {
            std::string all = v;
            for (size_t start = 0; start <= all.size();) {
                const size_t end = std::min(all.find(',', start), all.size());
                if (end > start)
                    out.push_back(all.substr(start, end - start));
                start = end + 1;
            }
        }
        return out;
    }();
    if (skips_active && !skip_vertex_shaders.empty()) {
        const std::string vs = hex_string(context.record.vertex_program.get(mem)->renderer_data->hash);
        for (const auto &prefix : skip_vertex_shaders) {
            if (vs.rfind(prefix, 0) == 0) {
                gpu_trace(context, fmt::format("skipped draw {} indices  vs {}", count, vs.substr(0, 16)));
                return;
            }
        }
    }
    if (fit_ui) {
        constexpr float base = 960.f / 544.f;
        const float sx = std::min(1.f, base / aspect);
        const float sy = std::min(1.f, aspect / base);
        const float dx = context.render_target->width * (1.f - sx) * anchor_x;
        const float dy = context.render_target->height * (1.f - sy) * anchor_y;
        auto viewport = context.viewport;
        viewport.x = dx + viewport.x * sx;
        viewport.y = dy + viewport.y * sy;
        viewport.width *= sx;
        viewport.height *= sy;
        auto clip = context.scissor;
        clip.offset.x = static_cast<int32_t>(dx + clip.offset.x * sx);
        clip.offset.y = static_cast<int32_t>(dy + clip.offset.y * sy);
        clip.extent.width = static_cast<uint32_t>(std::ceil(clip.extent.width * sx));
        clip.extent.height = static_cast<uint32_t>(std::ceil(clip.extent.height * sy));
        context.render_cmd.setViewport(0, viewport);
        context.render_cmd.setScissor(0, clip);
    }
    if (split_draw) {
        const uint32_t part = part_indices;
        for (uint32_t first = 0; first < count; first += part) {
            if (first > 0)
                context.copy_for_fetch(fetch_rect);
            context.render_cmd.drawIndexed(std::min<uint32_t>(part, static_cast<uint32_t>(count) - first), 1, first, 0, 0);
        }
    } else
        context.render_cmd.drawIndexed(count, instance_count, 0, 0, 0);
    if (fit_ui) {
        context.render_cmd.setViewport(0, context.viewport);
        context.render_cmd.setScissor(0, context.scissor);
    }
    if (trace_this_vertex_shader(context, mem)) {
        trace_vs_line(context, fmt::format("    draw {} indices x{}, query {} in {}, object {}", count, instance_count, context.is_in_query ? context.current_query_idx : -1,
                                   context.current_visibility_buffer ? log_hex(context.current_visibility_buffer->address) : std::string("none"), traced_object_id & 0xFFFF));
        if (traced_vertex_block1)
            trace_values(context, mem, "box", traced_vertex_block1 + (traced_object_id & 0xFFFF) * 32, 8);
        if (format == SCE_GXM_INDEX_FORMAT_U16 && indices && is_valid_addr_range(mem, indices.address(), indices.address() + 6)) {
            const uint16_t *idx = static_cast<const uint16_t *>(indices.get(mem));
            gpu_trace(context, fmt::format("    indices {} {} {}", idx[0], idx[1], idx[2]));
        }
    }
    if (gpu_trace_on())
        gpu_trace(context, fmt::format("draw {} indices x{}  vs {}  fs {}", count, instance_count,
                               hex_string(context.record.vertex_program.get(mem)->renderer_data->hash).substr(0, 16),
                               hex_string(context.record.fragment_program.get(mem)->renderer_data->hash).substr(0, 16)));

    context.vertex_uniform_storage_allocated = false;
    context.fragment_uniform_storage_allocated = false;
}

} // namespace renderer::vulkan
