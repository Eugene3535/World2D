#pragma once

#include <string>
#include <vector>

#include <cglm/struct/ivec2.h>

#define MAX_CHUNK_SIZE_IN_TILES 64u


struct TilePlane
{
    std::string textureName;
    uint32_t    texture;
    uint32_t    VAO; // Vertex Array Object
    uint32_t    VBO; // Vertex Buffer Object
    uint32_t    EBO; // Element Buffer Object

    struct Chunk
    {
        const void* indices; // offset in bytes
        uint32_t    count;   // number of indices
        uint32_t    width;   // in tiles
        uint32_t    height;  // in tiles
    };

    std::vector<Chunk> chunks;
    ivec2s             size;     // in chunks
    ivec2s             tileSize; // in pixels
};