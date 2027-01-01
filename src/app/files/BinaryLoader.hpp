#pragma once

#include <memory>

#include "files/TileMap.hpp"


class BinaryLoader final
{
public:
    struct Data
    {
        struct TilePlane
        {
            struct Chunk
            {
                uint64_t offset; // offset in bytes in EBO (const void* indices)
                uint32_t count;  // number of indices
                uint16_t width;  // in tiles
                uint16_t height; // in tiles
            };

            std::string           textureName;
            std::vector<float>    vertices;
            std::vector<uint32_t> indices;
            std::vector<Chunk>    chunks;
        };

        TilePlane background;
        TilePlane foreground;
        ivec2s    mapSize;
        ivec2s    tileSize;

        std::vector<TileMap::Object> objects;
    };

    BinaryLoader(const std::string& filename) noexcept;
    ~BinaryLoader();

    bool                  save(const Data& data) const noexcept;
    std::unique_ptr<Data> load() const noexcept;

private:
    std::string m_filename;
};