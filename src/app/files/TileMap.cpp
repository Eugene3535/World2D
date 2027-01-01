#include <algorithm>
#include <charconv>
#include <cstring>

#include "RapidXML/rapidxml.hpp"
#include "RapidXML/rapidxml_utils.hpp"

#include "files/FileProvider.hpp"
#include "files/TileMap.hpp"



std::unique_ptr<TileMap::Data> TileMap::loadFromFile(const std::filesystem::path& filePath) noexcept
{
    std::error_code ec;

    if (!std::filesystem::exists(filePath, ec))
        return nullptr;

    auto data = std::make_unique<TileMap::Data>();
    data->name = filePath.stem().string();

    auto                 document = std::make_unique<rapidxml::xml_document<char>>();
    rapidxml::file<char> xmlFile(filePath.string().c_str());
    document->parse<0>(xmlFile.data());
    const auto* mapNode = document->first_node("map");

    const auto* mapW  = mapNode->first_attribute("width");
    const auto* mapH  = mapNode->first_attribute("height");
    const auto* tileW = mapNode->first_attribute("tilewidth");
    const auto* tileH = mapNode->first_attribute("tileheight");

    const int32_t mapWidth   = mapW ? std::atoi(mapW->value()) : 0;
    const int32_t mapHeight  = mapH ? std::atoi(mapH->value()) : 0;
    const int32_t tileWidth  = tileW ? std::atoi(tileW->value()) : 0;
    const int32_t tileHeight = tileH ? std::atoi(tileH->value()) : 0;

    data->mapSize  = {mapWidth, mapHeight};
    data->tileSize = {tileWidth, tileHeight};

    if (!loadTilesets(static_cast<const void*>(mapNode), data.get()))
        return nullptr;

    if (!loadTileLayers(static_cast<const void*>(mapNode), data.get()))
        return nullptr;

    if (!loadObjects(static_cast<const void*>(mapNode), data.get()))
        return nullptr;

    return data;
}


bool TileMap::loadTilesets(const void* rootNode, Data* data) noexcept
{
    const auto* mapNode     = static_cast<const rapidxml::xml_node<char>*>(rootNode);
    auto*       tilesetNode = mapNode->first_node("tileset");

    while (tilesetNode)
    {
        const auto* imageNode = tilesetNode->first_node("image");

        if (!imageNode)
            continue;

        const auto* source = imageNode->first_attribute("source");

        if (!source)
            continue;

        const auto      fileName = std::filesystem::path(source->value()).filename().string();
        const auto      filePath = FileProvider::findPathToFile(fileName);
        std::error_code ec;

        if (!std::filesystem::exists(filePath, ec))
            return false;

        auto& tileset = data->tilesets.emplace_back();

        tileset.fileName = fileName;
        auto* tileCount  = tilesetNode->first_attribute("tilecount");
        auto* columns    = tilesetNode->first_attribute("columns");
        auto* firstGID   = tilesetNode->first_attribute("firstgid");

        tileset.tileCount = tileCount ? atoi(tileCount->value()) : 0;
        tileset.columns   = columns ? atoi(columns->value()) : 0;
        tileset.rows      = (!tileCount || !columns) ? 0 : tileset.tileCount / tileset.columns;
        tileset.firstGID  = firstGID ? atoi(firstGID->value()) : 0;

        tileset.width  = tileset.columns * data->tileSize.x;
        tileset.height = tileset.rows * data->tileSize.y;

        tilesetNode = tilesetNode->next_sibling("tileset");
    }

    return (!data->tilesets.empty());
}


bool TileMap::loadTileLayers(const void* rootNode, Data* data) noexcept
{
    const auto* mapNode   = static_cast<const rapidxml::xml_node<char>*>(rootNode);
    const auto* layerNode = mapNode->first_node("layer");
    auto& tilesets = data->tilesets;

    while (layerNode)
    {
        const auto* dataNode = layerNode->first_node("data");
        auto        tileNums = parseCSV(dataNode);

        if (tileNums.empty())
            return false;

        auto& layer = data->layers.emplace_back();

        if (const auto* name = layerNode->first_attribute("name"); name)
            layer.name = std::string(name->value(), name->value_size());

        const auto    tileRange = std::minmax_element(tileNums.begin(), tileNums.end());
        const int32_t minTile   = *tileRange.first;
        const int32_t maxTile   = *tileRange.second;

        auto currentTileset = std::find_if(tilesets.begin(),
                                           tilesets.end(),
                                           [minTile, maxTile](const TileMap::Tileset& ts)
                                           {
                                               return minTile >= (ts.firstGID - 1) &&
                                                      maxTile <= (ts.firstGID + ts.tileCount);
                                           });

        if (currentTileset == tilesets.end())
            return false;

        layer.tileset = &*currentTileset;
        layer.tiles.swap(tileNums);

        layerNode = layerNode->next_sibling("layer");
    }

    return (!data->layers.empty());
}


bool TileMap::loadObjects(const void* rootNode, Data* data) noexcept
{
    const auto* mapNode = static_cast<const rapidxml::xml_node<char>*>(rootNode);

    for (const auto* objectGroupNode = mapNode->first_node("objectgroup"); objectGroupNode != nullptr;
         objectGroupNode             = objectGroupNode->next_sibling("objectgroup"))
    {
        for (const auto* objectNode = objectGroupNode->first_node("object"); objectNode != nullptr;
             objectNode             = objectNode->next_sibling("object"))
        {
            auto& object = data->objects.emplace_back();

            for (auto attribute = objectNode->first_attribute(); attribute != nullptr;
                 attribute      = attribute->next_attribute())
            {
                if (strcmp(attribute->name(), "x") == 0)
                {
                    object.position.x = atoi(attribute->value());
                }
                else if (strcmp(attribute->name(), "y") == 0)
                {
                    object.position.y = atoi(attribute->value());
                }
                else if (strcmp(attribute->name(), "width") == 0)
                {
                    object.size.x = atoi(attribute->value());
                }
                else if (strcmp(attribute->name(), "height") == 0)
                {
                    object.size.y = atoi(attribute->value());
                }

                if (strcmp(attribute->name(), "name") == 0)
                    object.name = {attribute->value(), attribute->value_size()};
                else if (strcmp(attribute->name(), "class") == 0)
                    object.type = {attribute->value(), attribute->value_size()};
            }

            if (const auto* propertiesNode = objectNode->first_node("properties"); propertiesNode != nullptr)
            {
                for (auto* propertyNode = propertiesNode->first_node("property"); propertyNode != nullptr;
                     propertyNode       = propertyNode->next_sibling("property"))
                {
                    auto& property = object.properties.emplace_back();

                    std::string_view type;
                    std::string_view value;

                    for (const auto* attribute = propertyNode->first_attribute(); attribute;
                         attribute             = attribute->next_attribute())
                    {
                        if (strcmp(attribute->name(), "name") == 0)
                            property.name = {attribute->value(), attribute->value_size()};
                        else if (strcmp(attribute->name(), "type") == 0)
                            type = {attribute->value(), attribute->value_size()};
                        else if (strcmp(attribute->name(), "value") == 0)
                            value = {attribute->value(), attribute->value_size()};
                    }

                    if (type == "bool")
                    {
                        property.value = (value == "true") ? true : false;
                    }
                    else if (type == "int")
                    {
                        property.value = atoi(value.data());
                    }
                    else if (type == "float")
                    {
                        float result   = 0.f;
                        auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), result);

                        if (ec == std::errc())
                            property.value = result;
                    }
                    else
                    {
                        property.value = std::string(value);
                    }
                }
            }
        }
    }

    return (!data->objects.empty());
}


std::vector<uint32_t> TileMap::parseCSV(const void* node) noexcept
{
    const auto*      dataNode = static_cast<const rapidxml::xml_node<char>*>(node);
    std::string_view csv(dataNode->value(), dataNode->value_size());

    const auto commaCount = std::count_if(csv.begin(), csv.end(), [](const char c) { return c == ','; });

    std::vector<uint32_t> result;
    result.reserve(commaCount + 1);

    const char* begin = csv.data();
    const char* end   = begin + csv.size();

    while (begin < end)
    {
        while (begin < end && *begin == ' ')
            ++begin;

        uint32_t value = 0;
        auto [p, ec]   = std::from_chars(begin, end, value);

        if (ec == std::errc())
        {
            result.push_back(value);
            begin = p;
        }
        else
            ++begin;

        while (begin < end && (*begin == ',' || *begin == ' '))
            ++begin;
    }

    return result;
}