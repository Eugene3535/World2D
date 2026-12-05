#pragma once

#include <span>

#include "files/TmxLoader.hpp"
#include "graphics/tilemap/TilePlane.hpp"
#include "graphics/transform/Transform2D.hpp"


class TileMap : public Transform2D
{
public:
    TileMap(const std::string& locationName) noexcept;
    ~TileMap();

    bool open() noexcept;
    bool save() noexcept;

    const TilePlane& getBackground() const noexcept;
    const TilePlane& getForeground() const noexcept;

    ivec2s                       getMapSize() const noexcept;
    ivec2s                       getTileSize() const noexcept;
    std::span<TmxLoader::Object> getObjects() noexcept;

private:
    bool openFromFile(const std::string& fileName) noexcept;
    bool saveToFile(const class BinaryLoader* saver) noexcept;
    bool loadTextures(const class TmxLoader& loader) noexcept;
    void createBufferData(TilePlane& plane, void* bufferData) noexcept;
    void loadGraphics(const class TmxLoader& loader) noexcept;
    void cleanup() noexcept;

    std::string                    m_locationName;
    TilePlane                      m_background{};
    TilePlane                      m_foreground{};
    std::vector<TmxLoader::Object> m_objects;
    ivec2s                         m_mapSize{0, 0};
    ivec2s                         m_tileSize{0, 0};
    bool                           m_isLoaded{false};
};