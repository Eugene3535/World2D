#pragma once

#include "graphics/location/TilePlane.hpp"
#include "graphics/render/Drawable.hpp"


class ChunkRenderer : public Drawable
{
public:
    ChunkRenderer(const TilePlane& plane) noexcept;
    ~ChunkRenderer();

    void draw(const ivec4s& viewport) noexcept override;

private:
    void prepareChunks(const ivec4s& extents) noexcept;

    const TilePlane*              m_tilePlane;
    std::vector<TilePlane::Chunk> m_visibleChunks;
};
