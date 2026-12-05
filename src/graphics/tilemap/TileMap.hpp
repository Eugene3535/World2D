#pragma once

#include <span>

#include "graphics/transform/Transform2D.hpp"
#include "graphics/render/ChunkRenderer.hpp"
#include <files/TmxData.hpp>


class TileMap : public Transform2D
{
public:
    TileMap(const std::string& locationName) noexcept;
    ~TileMap();

    bool open() noexcept;
    bool save() noexcept;
    void drawBackground(const ivec4s& viewport) noexcept;
    void drawForeground(const ivec4s& viewport) noexcept;

    ivec2s               getMapSize() const noexcept;
    ivec2s               getTileSize() const noexcept;
    std::span<TmxObject> getObjects() noexcept;

private:
    bool openFromFile(const class BinaryLoader* loader) noexcept;
    bool saveToFile(const class BinaryLoader* saver) noexcept;
    bool loadTextures(const class TmxLoader& loader) noexcept;
    void createBufferData(TilePlane& plane, void* bufferData) noexcept;
    void loadGraphics(const class TmxLoader& loader) noexcept;
    void cleanup() noexcept;

    std::string            m_locationName;
    TilePlane              m_background{};
    TilePlane              m_foreground{};
    ChunkRenderer m_backgroundRenderer;
    ChunkRenderer m_foregroundRenderer;
    std::vector<TmxObject> m_objects;
    ivec2s                 m_mapSize{0, 0};
    ivec2s                 m_tileSize{0, 0};
    bool                   m_isLoaded{false};
};