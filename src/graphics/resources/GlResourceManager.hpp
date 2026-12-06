#pragma once

#include <span>
#include <string>
#include <vector>

#include <ankerl/unordered_dense.h>

class GlResourceManager
{
public:
    enum Resource : uint32_t
    {
        GLTexture2D,
        GLBuffer,
        GLVertexArray
    };

    GlResourceManager() noexcept;
    ~GlResourceManager();

    bool compilePrograms() noexcept;

    std::span<const uint32_t> getHandles(Resource type, uint32_t count) noexcept;
    void                      destroyHandles(Resource type, std::span<const uint32_t> handles) noexcept;
    uint32_t                  getProgram(const std::string& name) const noexcept;

    void reset() noexcept;

private:
    std::vector<uint32_t>                               m_textures;
    std::vector<uint32_t>                               m_buffers;
    std::vector<uint32_t>                               m_vertexArrays;
    ankerl::unordered_dense::map<std::string, uint32_t> m_shaderPrograms;
};