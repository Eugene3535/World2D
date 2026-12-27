#pragma once

#include <list>
#include <string>
#include <variant>
#include <vector>

#include <cglm/struct/ivec2.h>


class TmxLoader final
{
public:
    struct Tileset
    {
        std::string filename;
        uint32_t    width;
        uint32_t    height;
        uint32_t    columns;
        uint32_t    rows;
        uint32_t    tileCount;
        uint32_t    firstGID;
    };

    struct Layer
    {
        std::string           name;
        const Tileset*        tileset;
        std::vector<uint32_t> tiles;
    };

    struct Object
    {
        struct Property
        {
            std::string                                 name;
            std::variant<bool, int, float, std::string> value;
        };

        std::string name;
        std::string type;
        ivec2s      position;
        ivec2s      size;

        std::vector<Property> properties;
    };


    bool loadFromFile(const std::string& filename) noexcept;

    std::string         name;
    std::list<Layer>    layers;
    std::list<Tileset>  tilesets;
    std::vector<Object> objects;
    ivec2s              mapSize;
    ivec2s              tileSize;

private:
    bool                  loadTilesets(const void* rootNode) noexcept;
    bool                  loadTileLayers(const void* rootNode) noexcept;
    bool                  loadObjects(const void* rootNode) noexcept;
    std::vector<uint32_t> parseCSV(const void* node) noexcept;
};