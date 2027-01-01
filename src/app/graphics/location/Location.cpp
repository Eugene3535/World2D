#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <ranges>

#include <glad/glad.h>

#include "files/BinaryLoader.hpp"
#include "files/FileProvider.hpp"
#include "files/Shader.hpp"
#include "game/assets/AssetManager.hpp"
#include "graphics/location/Location.hpp"
#include "graphics/resources/GlResourceManager.hpp"
#include "graphics/texture/Texture2D.hpp"
#include "graphics/vao/VertexBufferLayout.hpp"


struct BufferData
{
    std::vector<float>    vertices;
    std::vector<uint32_t> indices;
    const TileMap::Layer* tileLayer;
};


Location::Location(const std::string& locationName) noexcept :
    Transform2D(),
    m_name(locationName)
{
    assert(!m_name.empty());
    assert(m_name.find_first_of("\\/") == std::string::npos);

    if (const size_t dot = m_name.rfind('.'); dot != std::string::npos)
        m_name = m_name.substr(0, dot); // erase extension
}


Location::~Location()
{
    cleanup();
}


bool Location::open() noexcept
{
    if (m_isLoaded)
        return true;

    namespace fs = std::filesystem;
    std::error_code ec;

    std::string fileName = m_name + ".bin";
    const auto  binFile  = FileProvider::findPathToFile(fileName);

    if (fs::exists(binFile, ec))
    {
        if (openFromFile(fileName))
            return true;
    }

    if (const size_t dot = fileName.rfind('.'); dot != std::string::npos)
        fileName.replace(dot + 1, fileName.size() - dot - 1, "tmx");

    const auto tmxFile = FileProvider::findPathToFile(fileName);

    TileMap loader;
    auto    tilemap = loader.loadFromFile(tmxFile);

    if (!tilemap)
        return false;

    m_mapSize  = tilemap->mapSize;
    m_tileSize = tilemap->tileSize;

    if (!loadTextures(tilemap.get()))
        return false;

    loadGraphics(tilemap.get());
    m_objects.swap(tilemap->objects);

    return m_isLoaded;
}


bool Location::save() noexcept
{
    if (!m_isLoaded)
        return false;

    auto binaryLoader = std::make_unique<BinaryLoader>(m_name + ".bin");

    return saveToFile(binaryLoader.get());
}


const TilePlane& Location::getBackground() const noexcept
{
    return m_background;
}


const TilePlane& Location::getForeground() const noexcept
{
    return m_foreground;
}


ivec2s Location::getMapSize() const noexcept
{
    return m_mapSize;
}


ivec2s Location::getTileSize() const noexcept
{
    return m_tileSize;
}


std::span<TileMap::Object> Location::getObjects() noexcept
{
    return m_objects;
}


bool Location::openFromFile(const std::string& fileName) noexcept
{
    BinaryLoader binaryLoader(fileName);
    auto         binaryData = binaryLoader.load();

    if (!binaryData)
        return false;

    m_mapSize              = binaryData->mapSize;
    m_tileSize             = binaryData->tileSize;
    const uint32_t chunksX = (m_mapSize.x + MAX_CHUNK_SIZE_IN_TILES - 1) / MAX_CHUNK_SIZE_IN_TILES;
    const uint32_t chunksY = (m_mapSize.y + MAX_CHUNK_SIZE_IN_TILES - 1) / MAX_CHUNK_SIZE_IN_TILES;

    { // Textures
        auto background = Assets->get<Texture2D>(binaryData->background.textureName);

        if (!background)
            return false;

        if (!background->loadFromFile(FileProvider::findPathToFile(binaryData->background.textureName)))
            return false;

        m_background.texture     = background.value().getHandle();
        m_background.textureName = binaryData->background.textureName;

        if (binaryData->background.textureName == binaryData->foreground.textureName)
        {
            m_foreground.texture     = background.value().getHandle();
            m_foreground.textureName = binaryData->background.textureName;
        }
        else
        {
            auto foreground = Assets->get<Texture2D>(binaryData->foreground.textureName);

            if (!foreground)
                return false;

            m_foreground.texture     = foreground.value().getHandle();
            m_foreground.textureName = binaryData->foreground.textureName;

            if (!foreground->loadFromFile(FileProvider::findPathToFile(binaryData->foreground.textureName)))
                return false;
        }
    }

    auto glResources = Assets->getResourceManager();
    auto buffers     = glResources->getHandles(GlResourceManager::GLBuffer, 4);

    m_background.VBO = buffers[0];
    m_background.EBO = buffers[1];
    m_foreground.VBO = buffers[2];
    m_foreground.EBO = buffers[3];

    m_background.chunks.resize(binaryData->background.chunks.size());
    m_background.size.x   = chunksX;
    m_background.size.y   = chunksY;
    m_background.tileSize = m_tileSize;

    for (size_t i = 0; i < m_background.chunks.size(); ++i)
    {
        auto& binChunk = binaryData->background.chunks[i];
        auto& chunk    = m_background.chunks[i];

        chunk.indices = reinterpret_cast<const void*>(binChunk.offset);
        chunk.count   = binChunk.count;
        chunk.width   = binChunk.width;
        chunk.height  = binChunk.height;
    }

    { // Background tile plane
        std::span<const float>    vertices = binaryData->background.vertices;
        std::span<const uint32_t> indices  = binaryData->background.indices;

        glNamedBufferStorage(m_background.VBO,
                             static_cast<GLsizeiptr>(vertices.size_bytes()),
                             vertices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);

        glNamedBufferStorage(m_background.EBO,
                             static_cast<GLsizeiptr>(indices.size_bytes()),
                             indices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);
    }

    if (!binaryData->foreground.chunks.empty()) // Foreground tile plane
    {
        std::span<const float>    vertices = binaryData->foreground.vertices;
        std::span<const uint32_t> indices  = binaryData->foreground.indices;

        glNamedBufferStorage(m_foreground.VBO,
                             static_cast<GLsizeiptr>(vertices.size_bytes()),
                             vertices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);

        glNamedBufferStorage(m_foreground.EBO,
                             static_cast<GLsizeiptr>(indices.size_bytes()),
                             indices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);

        m_foreground.chunks.resize(binaryData->foreground.chunks.size());
        m_foreground.size.x   = chunksX;
        m_foreground.size.y   = chunksY;
        m_foreground.tileSize = m_tileSize;

        for (size_t i = 0; i < m_foreground.chunks.size(); ++i)
        {
            auto& binChunk = binaryData->foreground.chunks[i];
            auto& chunk    = m_foreground.chunks[i];

            chunk.indices = reinterpret_cast<const void*>(binChunk.offset);
            chunk.count   = binChunk.count;
            chunk.width   = binChunk.width;
            chunk.height  = binChunk.height;
        }
    }

    auto vertexArrays = glResources->getHandles(GlResourceManager::GLVertexArray, 2);

    const std::array<VertexBufferLayout::Attribute, 1> attributes = {VertexBufferLayout::Attribute::Float4};
    VertexBufferLayout                                 layout(attributes);

    layout.createVertexInputState(vertexArrays[0], m_background.VBO);
    glVertexArrayElementBuffer(vertexArrays[0], m_background.EBO);

    if (!binaryData->foreground.chunks.empty())
    {
        layout.createVertexInputState(vertexArrays[1], m_foreground.VBO);
        glVertexArrayElementBuffer(vertexArrays[1], m_foreground.EBO);
    }

    m_background.VAO = vertexArrays[0];
    m_foreground.VAO = vertexArrays[1];

    std::swap(binaryData->objects, m_objects);
    m_isLoaded = true;

    return m_isLoaded;
}


template <class T>
static bool try_get_gpu_data(std::vector<T>& buffer, uint32_t handle)
{
    GLint bufferSize;
    glGetNamedBufferParameteriv(handle, GL_BUFFER_SIZE, &bufferSize);

    void* mapped = glMapNamedBufferRange(handle, 0, bufferSize, GL_MAP_READ_BIT);

    if (!mapped)
        return false;

    buffer.resize(bufferSize / (sizeof(T)));
    memcpy(buffer.data(), mapped, bufferSize);

    glUnmapNamedBuffer(handle);

    return true;
}


bool Location::saveToFile(const BinaryLoader* saver) noexcept
{
    if (!m_isLoaded)
        return false;

    BinaryLoader::Data data;

    data.mapSize                = m_mapSize;
    data.tileSize               = m_tileSize;
    data.background.textureName = m_background.textureName;
    data.foreground.textureName = m_foreground.textureName;

    std::vector<BinaryLoader::Data::TilePlane::Chunk> fileChunks;
    std::vector<float>                                vertices;
    std::vector<uint32_t>                             indices;

    fileChunks.resize(m_background.chunks.size());
    const auto& backgroundChunks = m_background.chunks;

    for (size_t i = 0; i < fileChunks.size(); ++i)
    {
        auto& chunk  = fileChunks[i];
        chunk.offset = reinterpret_cast<uintptr_t>(backgroundChunks[i].indices);
        chunk.count  = backgroundChunks[i].count;
        chunk.width  = backgroundChunks[i].width;
        chunk.height = backgroundChunks[i].height;
    }

    if (!try_get_gpu_data<float>(vertices, m_background.VBO))
        return false;

    if (!try_get_gpu_data<uint32_t>(indices, m_background.EBO))
        return false;

    data.background.chunks.swap(fileChunks);
    data.background.vertices.swap(vertices);
    data.background.indices.swap(indices);

    if (!m_foreground.chunks.empty())
    {
        fileChunks.resize(m_foreground.chunks.size());
        const auto& foregroundChunks = m_foreground.chunks;

        for (size_t i = 0; i < fileChunks.size(); ++i)
        {
            auto& chunk  = fileChunks[i];
            chunk.offset = reinterpret_cast<uint64_t>(foregroundChunks[i].indices);
            chunk.count  = foregroundChunks[i].count;
            chunk.width  = backgroundChunks[i].width;
            chunk.height = backgroundChunks[i].height;
        }

        if (!try_get_gpu_data<float>(vertices, m_foreground.VBO))
            return false;

        if (!try_get_gpu_data<uint32_t>(indices, m_foreground.EBO))
            return false;

        data.foreground.chunks.swap(fileChunks);
        data.foreground.vertices.swap(vertices);
        data.foreground.indices.swap(indices);
    }

    if (!m_objects.empty())
    {
        data.objects.reserve(m_objects.size());
        data.objects.assign(m_objects.begin(), m_objects.end());
    }

    return saver->save(data);
}


bool Location::loadTextures(const TileMap::Data* data) noexcept
{
    const auto& tileLayers = data->layers;

    auto planeB = std::find_if(tileLayers.begin(),
                               tileLayers.end(),
                               [](const TileMap::Layer& plane) -> bool { return plane.name == "Background"; });

    auto planeA = std::find_if(tileLayers.begin(),
                               tileLayers.end(),
                               [](const TileMap::Layer& plane) -> bool { return plane.name == "Foreground"; });

    if (planeB == tileLayers.end()) // At least one tile layer must exist.
        return false;

    auto background = Assets->get<Texture2D>(planeB->tileset->fileName);

    if (!background.has_value())
        return false;

    if (!background->loadFromImage(planeB->tileset->source))
        return false;

    m_background.texture     = background.value().getHandle();
    m_background.textureName = planeB->tileset->fileName;

    auto foreground = Assets->get<Texture2D>(planeA->tileset->fileName);

    if (!foreground)
        return false;

    m_foreground.texture     = foreground.value().getHandle();
    m_foreground.textureName = planeA->tileset->fileName;

    return true;
}


void Location::createBufferData(TilePlane& plane, void* bufferData) noexcept
{
    auto*       data  = static_cast<BufferData*>(bufferData);
    const auto* layer = data->tileLayer;

    std::span<const uint32_t> tiles   = layer->tiles;
    const auto*               tileset = layer->tileset;

    auto& vertices = data->vertices;
    auto& indices  = data->indices;

    const uint32_t tileCount = std::ranges::count_if(tiles, [](uint32_t n) { return n != 0; });

    vertices.reserve(static_cast<size_t>(tileCount * 16));
    indices.reserve(static_cast<size_t>(tileCount * 6));

    const vec2s ratio = {1.f / static_cast<float>(tileset->source.width), 1.f / static_cast<float>(tileset->source.height)};

    const uint32_t chunksX = (m_mapSize.x + MAX_CHUNK_SIZE_IN_TILES - 1) / MAX_CHUNK_SIZE_IN_TILES;
    const uint32_t chunksY = (m_mapSize.y + MAX_CHUNK_SIZE_IN_TILES - 1) / MAX_CHUNK_SIZE_IN_TILES;

    std::vector<TilePlane::Chunk> chunks(chunksX * chunksY, {nullptr, 0});

    for (uint32_t i = 0; i < chunksY; ++i)
    {
        for (uint32_t j = 0; j < chunksX; ++j)
        {
            const uint32_t cy = i * MAX_CHUNK_SIZE_IN_TILES; // global chunk Y
            const uint32_t cx = j * MAX_CHUNK_SIZE_IN_TILES; // global chunk X

            const uint32_t chunkHeight = std::min(MAX_CHUNK_SIZE_IN_TILES, m_mapSize.y - cy);
            const uint32_t chunkWidth  = std::min(MAX_CHUNK_SIZE_IN_TILES, m_mapSize.x - cx);

            auto* chunk = chunks.data() + i * chunksX + j;

            assert(chunk->count == 0);
            chunk->indices = reinterpret_cast<const void*>(indices.size() * sizeof(uint32_t));
            chunk->width   = chunkWidth;
            chunk->height  = chunkHeight;

            size_t tile = static_cast<size_t>(cy * m_mapSize.x + cx);

            for (int32_t y = 0; y < chunkHeight; ++y)
            {
                for (int32_t x = 0; x < chunkWidth; ++x)
                {
                    const uint32_t tileId = tiles[tile + x];

                    if (!tileId)
                        continue;

                    //  Positions
                    const float globalX = static_cast<float>((cx + x) * m_tileSize.x);
                    const float globalY = static_cast<float>((cy + y) * m_tileSize.y);

                    const vec2s leftBottom  = {globalX, globalY + m_tileSize.y};
                    const vec2s rightBottom = {globalX + m_tileSize.x, globalY + m_tileSize.y};
                    const vec2s rightTop    = {globalX + m_tileSize.x, globalY};
                    const vec2s leftTop     = {globalX, globalY};

                    //  UV
                    const int32_t tileNum = tileId - tileset->firstGID;

                    const int32_t vY = (tileNum >= tileset->columns) ? (tileNum / tileset->columns) : 0;
                    const int32_t vX = tileNum % tileset->columns;

                    const int32_t offsetX = vX * m_tileSize.x;
                    const int32_t offsetY = vY * m_tileSize.y;

                    const float left   = offsetX * ratio.x;
                    const float top    = offsetY * ratio.y;
                    const float right  = (offsetX + m_tileSize.x) * ratio.x;
                    const float bottom = (offsetY + m_tileSize.y) * ratio.y;

                    vertices.push_back(leftBottom.x);
                    vertices.push_back(leftBottom.y);
                    vertices.push_back(left);
                    vertices.push_back(bottom);

                    vertices.push_back(rightBottom.x);
                    vertices.push_back(rightBottom.y);
                    vertices.push_back(right);
                    vertices.push_back(bottom);

                    vertices.push_back(rightTop.x);
                    vertices.push_back(rightTop.y);
                    vertices.push_back(right);
                    vertices.push_back(top);

                    vertices.push_back(leftTop.x);
                    vertices.push_back(leftTop.y);
                    vertices.push_back(left);
                    vertices.push_back(top);

                    const uint32_t vertexIndex = (vertices.size() >> 2) - 4;

                    indices.push_back(vertexIndex);
                    indices.push_back(vertexIndex + 1u);
                    indices.push_back(vertexIndex + 2u);

                    indices.push_back(vertexIndex);
                    indices.push_back(vertexIndex + 2u);
                    indices.push_back(vertexIndex + 3u);

                    chunk->count += 6;
                }

                tile += m_mapSize.x;
            }
        }
    }

    plane.chunks.swap(chunks);
    plane.size.x   = static_cast<int32_t>(chunksX);
    plane.size.y   = static_cast<int32_t>(chunksY);
    plane.tileSize = m_tileSize;
}


void Location::loadGraphics(const TileMap::Data* data) noexcept
{
    auto glResources = Assets->getResourceManager();

    const auto& layers  = data->layers;
    auto        buffers = glResources->getHandles(GlResourceManager::GLBuffer, 4);

    m_background.VBO = buffers[0];
    m_background.EBO = buffers[1];
    m_foreground.VBO = buffers[2];
    m_foreground.EBO = buffers[3];

    { // Background tile plane
        BufferData data;
        data.tileLayer = &layers.front();
        createBufferData(m_background, static_cast<void*>(&data));

        std::span<const float>    vertices = data.vertices;
        std::span<const uint32_t> indices  = data.indices;

        glNamedBufferStorage(m_background.VBO,
                             static_cast<GLsizeiptr>(vertices.size_bytes()),
                             vertices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);

        glNamedBufferStorage(m_background.EBO,
                             static_cast<GLsizeiptr>(indices.size_bytes()),
                             indices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);
    }

    if (layers.size() > 1) // Foreground tile plane
    {
        BufferData data;
        data.tileLayer = &layers.back();
        createBufferData(m_foreground, static_cast<void*>(&data));

        std::span<const float>    vertices = data.vertices;
        std::span<const uint32_t> indices  = data.indices;

        glNamedBufferStorage(m_foreground.VBO,
                             static_cast<GLsizeiptr>(vertices.size_bytes()),
                             vertices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);

        glNamedBufferStorage(m_foreground.EBO,
                             static_cast<GLsizeiptr>(indices.size_bytes()),
                             indices.data(),
                             GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT);
    }

    auto vertexArrays = glResources->getHandles(GlResourceManager::GLVertexArray, 2);

    const std::array<VertexBufferLayout::Attribute, 1> attributes = {VertexBufferLayout::Attribute::Float4};
    VertexBufferLayout                                 layout(attributes);

    layout.createVertexInputState(vertexArrays[0], m_background.VBO);
    glVertexArrayElementBuffer(vertexArrays[0], m_background.EBO);

    if (layers.size() > 1)
    {
        layout.createVertexInputState(vertexArrays[1], m_foreground.VBO);
        glVertexArrayElementBuffer(vertexArrays[1], m_foreground.EBO);
    }

    m_background.VAO = vertexArrays[0];
    m_foreground.VAO = vertexArrays[1];

    m_isLoaded = true;
}


void Location::cleanup() noexcept
{
    if (!m_isLoaded)
        return;

    auto glResources = Assets->getResourceManager();

    const std::array<GLuint, 2> vertexArrays = {m_background.VAO, m_foreground.VAO};
    glResources->destroyHandles(GlResourceManager::GLVertexArray, vertexArrays);

    const std::array<GLuint, 4> buffers = {m_background.VBO, m_background.EBO, m_foreground.VBO, m_foreground.EBO};
    glResources->destroyHandles(GlResourceManager::GLBuffer, buffers);

    const std::array<GLuint, 2> textures = {m_background.texture, m_foreground.texture};
    glResources->destroyHandles(GlResourceManager::GLTexture2D, textures);

    memset(&m_background, 0, sizeof(m_background));
    memset(&m_foreground, 0, sizeof(m_foreground));

    m_isLoaded = false;
}
