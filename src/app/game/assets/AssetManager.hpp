#pragma once

#include <optional>
#include <type_traits>

#include "graphics/resources/GlResourceManager.hpp"
#include "graphics/texture/Texture2D.hpp"


class AssetManager final
{
public:
    AssetManager(GlResourceManager& glResources) noexcept;
    ~AssetManager();

    template <class T>
    std::optional<T> get(const std::string& name) noexcept
    {
        if constexpr (std::is_same_v<T, Texture2D>)
        {
            return findOrLoad<Texture2D>(name, m_textures);
        }

        return std::nullopt;
    }

    GlResourceManager*   getResourceManager() noexcept;
    static AssetManager* getInstance() noexcept;

private:
    template <class T>
    std::optional<T> findOrLoad(const std::string& name, ankerl::unordered_dense::map<std::string, T>& container) noexcept
    {
        if (auto it = container.find(name); it != container.end())
            return std::make_optional<Texture2D>(it->second);

        if constexpr (std::is_same_v<T, Texture2D>)
        {
            auto textures           = m_glResources->getHandles(GlResourceManager::GLTexture2D, 1);
            auto [iterator, result] = container.try_emplace(name, textures[0]);

            if (result)
                return std::make_optional<Texture2D>(iterator->second);

            m_glResources->destroyHandles(GlResourceManager::GLTexture2D, textures);
        }

        return std::nullopt;
    }


    GlResourceManager*                                   m_glResources;
    ankerl::unordered_dense::map<std::string, Texture2D> m_textures;
};

#define Assets AssetManager::getInstance()