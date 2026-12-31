#include "rendering_3d.hpp"
#include "../core/core.hpp"
#include "../physics/physics.hpp"
#include "../platformer_character/platformer_character.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include <cstring>

namespace paradigm::rendering_3d {

    static SDL_GPUDevice* g_device = nullptr;
    static SDL_Window* g_window = nullptr;
    static SDL_GPUGraphicsPipeline* g_pipeline = nullptr;
    static SDL_GPUBuffer* g_vertex_buffer = nullptr;
    static SDL_GPUBuffer* g_index_buffer = nullptr;

    struct UniformData {
        glm::mat4 mvp;
        glm::vec4 color;
    };

    // Unit cube centered at origin with half-extents of 1.0
    // (we scale by BoxCollider half-extents in the model matrix)
    static const glm::vec3 kCubeVertices[8] = {
        {-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
        { 1.0f,  1.0f, -1.0f}, {-1.0f,  1.0f, -1.0f},
        {-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
        { 1.0f,  1.0f,  1.0f}, {-1.0f,  1.0f,  1.0f}
    };

    static const uint16_t kCubeIndices[36] = {
        // Front (+Z)
        4, 5, 6,  6, 7, 4,
        // Back (-Z)
        1, 0, 3,  3, 2, 1,
        // Left (-X)
        0, 4, 7,  7, 3, 0,
        // Right (+X)
        5, 1, 2,  2, 6, 5,
        // Top (+Y)
        7, 6, 2,  2, 3, 7,
        // Bottom (-Y)
        0, 1, 5,  5, 4, 0
    };

    static SDL_GPUShader* load_shader(const char* path, SDL_GPUShaderStage stage, Uint32 num_uniform_buffers) {
        size_t code_size = 0;
        void* code = SDL_LoadFile(path, &code_size);
        if (!code) {
            SDL_Log("Failed to load shader %s: %s", path, SDL_GetError());
            return nullptr;
        }

        SDL_GPUShaderCreateInfo info{};
        info.code = static_cast<const Uint8*>(code);
        info.code_size = code_size;
        info.entrypoint = "main";
        info.format = SDL_GPU_SHADERFORMAT_SPIRV;
        info.stage = stage;
        info.num_uniform_buffers = num_uniform_buffers;

        SDL_GPUShader* shader = SDL_CreateGPUShader(g_device, &info);
        SDL_free(code);

        if (!shader) {
            SDL_Log("SDL_CreateGPUShader failed for %s: %s", path, SDL_GetError());
        }
        return shader;
    }

    bool init(SDL_Window* window) {
        g_window = window;

        g_device = SDL_CreateGPUDevice(
            SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL,
            true,
            nullptr
        );
        if (!g_device) {
            SDL_Log("SDL_CreateGPUDevice failed: %s", SDL_GetError());
            return false;
        }

        if (!SDL_ClaimWindowForGPUDevice(g_device, g_window)) {
            SDL_Log("SDL_ClaimWindowForGPUDevice failed: %s", SDL_GetError());
            SDL_DestroyGPUDevice(g_device);
            g_device = nullptr;
            return false;
        }

        // 1. Load compiled SPIR-V shaders (paths relative to where you run the binary)
        SDL_GPUShader* vert_shader = load_shader("shaders/cube.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, 1);
        SDL_GPUShader* frag_shader = load_shader("shaders/cube.frag.spv", SDL_GPU_SHADERSTAGE_FRAGMENT, 0);
        if (!vert_shader || !frag_shader) {
            if (vert_shader) SDL_ReleaseGPUShader(g_device, vert_shader);
            if (frag_shader) SDL_ReleaseGPUShader(g_device, frag_shader);
            return false;
        }

        // 2. Describe vertex layout (1 attribute: vec3 position at location 0)
        SDL_GPUVertexBufferDescription vb_desc{};
        vb_desc.slot = 0;
        vb_desc.pitch = sizeof(glm::vec3);
        vb_desc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute v_attr{};
        v_attr.location = 0;
        v_attr.buffer_slot = 0;
        v_attr.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        v_attr.offset = 0;

        SDL_GPUColorTargetDescription color_target_desc{};
        color_target_desc.format = SDL_GetGPUSwapchainTextureFormat(g_device, g_window);

        SDL_GPUGraphicsPipelineCreateInfo pipe_info{};
        pipe_info.vertex_shader = vert_shader;
        pipe_info.fragment_shader = frag_shader;
        pipe_info.vertex_input_state.vertex_buffer_descriptions = &vb_desc;
        pipe_info.vertex_input_state.num_vertex_buffers = 1;
        pipe_info.vertex_input_state.vertex_attributes = &v_attr;
        pipe_info.vertex_input_state.num_vertex_attributes = 1;
        pipe_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipe_info.target_info.color_target_descriptions = &color_target_desc;
        pipe_info.target_info.num_color_targets = 1;

        g_pipeline = SDL_CreateGPUGraphicsPipeline(g_device, &pipe_info);

        // Shaders are no longer needed once baked into the pipeline
        SDL_ReleaseGPUShader(g_device, vert_shader);
        SDL_ReleaseGPUShader(g_device, frag_shader);

        if (!g_pipeline) {
            SDL_Log("SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());
            return false;
        }

        // 3. Create GPU vertex & index buffers
        SDL_GPUBufferCreateInfo vb_info{};
        vb_info.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        vb_info.size = sizeof(kCubeVertices);
        g_vertex_buffer = SDL_CreateGPUBuffer(g_device, &vb_info);

        SDL_GPUBufferCreateInfo ib_info{};
        ib_info.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        ib_info.size = sizeof(kCubeIndices);
        g_index_buffer = SDL_CreateGPUBuffer(g_device, &ib_info);

        // 4. Upload cube geometry using a transfer buffer
        SDL_GPUTransferBufferCreateInfo tb_info{};
        tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tb_info.size = sizeof(kCubeVertices) + sizeof(kCubeIndices);
        SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(g_device, &tb_info);

        Uint8* mapped = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(g_device, transfer, false));
        std::memcpy(mapped, kCubeVertices, sizeof(kCubeVertices));
        std::memcpy(mapped + sizeof(kCubeVertices), kCubeIndices, sizeof(kCubeIndices));
        SDL_UnmapGPUTransferBuffer(g_device, transfer);

        SDL_GPUCommandBuffer* upload_cmd = SDL_AcquireGPUCommandBuffer(g_device);
        SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(upload_cmd);

        SDL_GPUTransferBufferLocation vb_src{ transfer, 0 };
        SDL_GPUBufferRegion vb_dst{ g_vertex_buffer, 0, sizeof(kCubeVertices) };
        SDL_UploadToGPUBuffer(copy_pass, &vb_src, &vb_dst, false);

        SDL_GPUTransferBufferLocation ib_src{ transfer, sizeof(kCubeVertices) };
        SDL_GPUBufferRegion ib_dst{ g_index_buffer, 0, sizeof(kCubeIndices) };
        SDL_UploadToGPUBuffer(copy_pass, &ib_src, &ib_dst, false);

        SDL_EndGPUCopyPass(copy_pass);
        SDL_SubmitGPUCommandBuffer(upload_cmd);
        SDL_ReleaseGPUTransferBuffer(g_device, transfer);

        return true;
    }

    void update(entt::registry& registry, const glm::mat4& view, const glm::mat4& projection) {
        if (!g_device || !g_window || !g_pipeline) return;

        SDL_GPUCommandBuffer* cmdbuf = SDL_AcquireGPUCommandBuffer(g_device);
        if (!cmdbuf) return;

        SDL_GPUTexture* swapchain_texture = nullptr;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, g_window, &swapchain_texture, nullptr, nullptr)) {
            SDL_CancelGPUCommandBuffer(cmdbuf);
            return;
        }

        if (swapchain_texture) {
            SDL_GPUColorTargetInfo color_target{};
            color_target.texture = swapchain_texture;
            color_target.clear_color = { 0.08f, 0.08f, 0.12f, 1.0f };
            color_target.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmdbuf, &color_target, 1, nullptr);
            SDL_BindGPUGraphicsPipeline(pass, g_pipeline);

            SDL_GPUBufferBinding vb_binding{ g_vertex_buffer, 0 };
            SDL_BindGPUVertexBuffers(pass, 0, &vb_binding, 1);

            SDL_GPUBufferBinding ib_binding{ g_index_buffer, 0 };
            SDL_BindGPUIndexBuffer(pass, &ib_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

            glm::mat4 vp = projection * view;

            // Draw every entity that has a Transform and a BoxCollider
            auto entities = registry.view<core::Transform, physics::BoxCollider>();
            for (auto [entity, transform, collider] : entities.each()) {
                glm::mat4 model(1.0f);
                model = glm::translate(model, transform.position);
                model = model * glm::mat4_cast(transform.rotation);
                model = glm::scale(model, collider.half_extents);

                UniformData ubo{};
                ubo.mvp = vp * model;

                // Bright orange for the player, cool grey for floors
                if (registry.all_of<platformer_character::PlatformerCharacter>(entity)) {
                    ubo.color = { 0.95f, 0.45f, 0.15f, 1.0f };
                } else {
                    ubo.color = { 0.55f, 0.60f, 0.70f, 1.0f };
                }

                SDL_PushGPUVertexUniformData(cmdbuf, 0, &ubo, sizeof(ubo));
                SDL_DrawGPUIndexedPrimitives(pass, 36, 1, 0, 0, 0);
            }

            SDL_EndGPURenderPass(pass);
        }

        SDL_SubmitGPUCommandBuffer(cmdbuf);
    }

    void shutdown() {
        if (g_device) {
            if (g_pipeline) SDL_ReleaseGPUGraphicsPipeline(g_device, g_pipeline);
            if (g_vertex_buffer) SDL_ReleaseGPUBuffer(g_device, g_vertex_buffer);
            if (g_index_buffer) SDL_ReleaseGPUBuffer(g_device, g_index_buffer);
            if (g_window) SDL_ReleaseWindowFromGPUDevice(g_device, g_window);
            SDL_DestroyGPUDevice(g_device);
        }
        g_pipeline = nullptr;
        g_vertex_buffer = nullptr;
        g_index_buffer = nullptr;
        g_device = nullptr;
        g_window = nullptr;
    }

}
