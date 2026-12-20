#include <span>

#include <glad/glad.h>

#include "graphics/render/ChunkRenderer.hpp"


ChunkRenderer::ChunkRenderer(const TilePlane& plane) noexcept :
    m_tilePlane(&plane)
{
}


ChunkRenderer::~ChunkRenderer() = default;


void ChunkRenderer::draw(const ivec4s& viewport) noexcept
{
    prepareChunks(viewport);

    if (m_visibleChunks.empty())
        return;

    glBindTextureUnit(0, m_tilePlane->texture);
    glBindVertexArray(m_tilePlane->VAO);

    for (const auto& chunk : m_visibleChunks)
        glDrawElements(GL_TRIANGLES, chunk.count, GL_UNSIGNED_SHORT, chunk.indices);

    glBindVertexArray(0);
    glBindTextureUnit(0, 0);
}


void ChunkRenderer::prepareChunks(const ivec4s& extents) noexcept
{
    std::span<const TilePlane::Chunk> chunks = m_tilePlane->chunks;

    if (chunks.empty())
        return;

    m_visibleChunks.clear();

    if (chunks.size() == 1)
    {
        const auto& chunk = chunks[0];

        if (chunk.count)
            m_visibleChunks.push_back(chunk);

        return;
    }

    const int32_t chunkPixelWidth  = MAX_CHUNK_SIZE_IN_TILES * m_tilePlane->tileSize.x;
    const int32_t chunkPixelHeight = MAX_CHUNK_SIZE_IN_TILES * m_tilePlane->tileSize.y;

    int32_t left   = extents.x / chunkPixelWidth;
    int32_t top    = extents.y / chunkPixelHeight;
    int32_t right  = extents.z / chunkPixelWidth;
    int32_t bottom = extents.w / chunkPixelHeight;

    if ((left == top) && (left == right) && (left == bottom))
    {
        const auto& chunk = chunks[static_cast<size_t>(left)];

        if (chunk.count)
            m_visibleChunks.push_back(chunk);

        return;
    }

    for (int32_t y = top; y <= bottom; ++y)
    {
        for (int32_t x = left; x <= right; ++x)
        {
            const size_t index = y * m_tilePlane->size.x + x;

            if (index < chunks.size())
                m_visibleChunks.push_back(chunks[index]);
        }
    }

    size_t index = 0;

    while (index < m_visibleChunks.size())
    {
        bool shouldRemove = false;

        if (m_visibleChunks[index].count == 0)
        {
            shouldRemove = true;
        }
        else
        {
            for (size_t j = 0; j < index; ++j)
            {
                if (m_visibleChunks[j].indices == m_visibleChunks[index].indices)
                {
                    shouldRemove = true;
                    break;
                }
            }
        }

        if (shouldRemove)
        {
            m_visibleChunks[index] = m_visibleChunks.back();
            m_visibleChunks.pop_back();
        }
        else
        {
            ++index;
        }
    }
}