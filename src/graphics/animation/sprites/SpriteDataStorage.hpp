#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <ankerl/unordered_dense.h>
#include <cglm/struct/ivec4.h>


class SpriteDataStorage final
{
public:
    SpriteDataStorage() noexcept;
    SpriteDataStorage(const SpriteDataStorage&) noexcept            = delete;
    SpriteDataStorage(SpriteDataStorage&&) noexcept                 = delete;
    SpriteDataStorage& operator=(const SpriteDataStorage&) noexcept = delete;
    SpriteDataStorage& operator=(SpriteDataStorage&&) noexcept      = delete;
    ~SpriteDataStorage();

    void createSprite(const std::string& name, uint32_t texture) noexcept;
    void createSprite(const std::string& name, uint32_t texture, const ivec4s& frame) noexcept;

    void createLinearAnimaton(const std::string& name, uint32_t texture, int duration) noexcept;
    void createGridAnimaton(const std::string& name, uint32_t texture, int columns, int rows) noexcept;
    void createCustomAnimaton(const std::string& name, uint32_t texture, std::span<const ivec4s> frames) noexcept;

    void loadSpriteSheet(const std::filesystem::path& filePath, uint32_t texture) noexcept;

    std::optional<struct SpriteData>   getSprite(const std::string& name) const noexcept;
    std::span<const struct SpriteData> getAnimation(const std::string& name) const noexcept;

    void pushVerticesOnGPU(const uint32_t vertexBuffer) noexcept;

private:
    void addSprite(const uint32_t texture, const ivec4s frame, const vec2s ratio) noexcept;

    using sprite_range = std::pair<uint32_t, uint32_t>; // start sprite number, count ( single = 1, animation = n )
    ankerl::unordered_dense::map<std::string, sprite_range> m_animations;

    std::vector<struct SpriteData> m_sprites;
    std::vector<float>             m_vertices;
    bool                           m_isLocked{false};
};