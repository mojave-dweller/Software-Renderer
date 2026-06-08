#include "ModelImporter.h"

#include <exception>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include "SRMath.h"

using json = nlohmann::json;

ModelImporter::ModelImporter(const std::string& path)
{
    ModelFormat format = ModelFormat::UNKNOWN;

    std::string extension = path.substr(path.rfind('.'));

    if (extension == ".obj") format = ModelFormat::OBJ;
    else if (extension == ".gltf") format = ModelFormat::GLTF;
    else if (extension == ".glb") format = ModelFormat::GLB;

    switch (format)
    {
    case ModelFormat::OBJ: vertices = ImportOBJ(path); break;
    case ModelFormat::GLTF: vertices = ImportGLTF(path); break;
    case ModelFormat::GLB: vertices = ImportGLB(path); break;
    default: std::cerr << "Unsupported file format: " << extension << "\n"; break;
    }
}

ModelImporter::~ModelImporter()
{}

std::vector<ModelVertex> ModelImporter::GetVertices() const
{
    return vertices;
}

std::vector<unsigned int> ModelImporter::GetIndices() const
{
    return indices;
}

std::vector<ModelVertex> ModelImporter::ImportOBJ(const std::string& path)
{
    std::vector<ModelVertex> vertices;

    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec2> texCoords;

    std::ifstream obj(path);
    if (!obj.is_open())
    {
        std::cerr << "Could not open file: " << path << "\n";
        return vertices;
    }

    std::string line;
    while (std::getline(obj, line)) {
        std::istringstream stream(line);
        std::string prefix;
        stream >> prefix;
        if (prefix == "vn") {
            Vec3 normal;
            stream >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        }
        else if (prefix == "vt") {
            Vec2 texCoord;
            stream >> texCoord.x >> texCoord.y;
            texCoords.push_back(texCoord);
        }
        else if (prefix == "v") {
            Vec3 position;
            stream >> position.x >> position.y >> position.z;
            positions.push_back(position);
        }
        else if (prefix == "f")
        {
            std::vector<std::string> cornerTokens;
            std::string corner;
            while (stream >> corner)
                cornerTokens.push_back(corner);

            int faceCount = cornerTokens.size();

            std::vector<ModelVertex> corners(faceCount);

            for (int i = 0; i < faceCount; i++)
            {
                std::string corner = cornerTokens[i];

                for (char& c : corner)
                    if (c == '/') c = ' ';

                int positionIndex, texCoordIndex, normalIndex;
                std::istringstream cornerStream(corner);
                cornerStream >> positionIndex >> texCoordIndex >> normalIndex;

                positionIndex--;
                texCoordIndex--;
                normalIndex--;

                corners[i].position = positions[positionIndex];
                corners[i].normal = normals[normalIndex];
                corners[i].uv = texCoords[texCoordIndex];
            }

            // fan triangulation -- handles triangles, quads, and any polygon
            for (int i = 1; i + 1 < faceCount; i++) {
                vertices.push_back(corners[0]);
                vertices.push_back(corners[i]);
                vertices.push_back(corners[i + 1]);
            }
        }
    }
    obj.close();
    return vertices;
}

std::vector<ModelVertex> ModelImporter::ImportGLTF(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Could not open GLTF file: " << path << "\n";
        return {};
    }
    json data = json::parse(file);
    file.close();

    std::string binFileName = data["buffers"][0]["uri"].get<std::string>();
    std::string directory = std::filesystem::path(path).parent_path().string();
    std::string binPath = (std::filesystem::path(directory) / binFileName).string();

    std::ifstream binFile(binPath, std::ios::binary);
    if (!binFile.is_open()) {
        std::cerr << "Could not open bin file: " << binPath << "\n";
        return {};
    }

    std::vector<char> rawBuffer(
        (std::istreambuf_iterator<char>(binFile)),
        std::istreambuf_iterator<char>()
    );
    std::vector<unsigned char> binaryBuffer(rawBuffer.begin(), rawBuffer.end());
    binFile.close();

    return ParseGLTF(data, binaryBuffer);
}

std::vector<ModelVertex> ModelImporter::ImportGLB(const std::string& path)
{
    std::vector<ModelVertex> vertices;
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Could not open GLB file: " << path << "\n";
        return vertices;
    }

    // read entire file into buffer
    std::vector<char> rawBuffer(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    file.close();

    // skip 12 byte file header
    // read JSON chunk header
    uint32_t jsonChunkLength;
    memcpy(&jsonChunkLength, &rawBuffer[12], sizeof(uint32_t));

    // extract JSON chunk data (starts at byte 20)
    std::string jsonString(rawBuffer.begin() + 20, rawBuffer.begin() + 20 + jsonChunkLength);
    json data = json::parse(jsonString);

    // read binary chunk header (comes after JSON chunk)
    // 12 (file header) + 8 (json chunk header) + jsonChunkLength = start of binary chunk header
    int binaryChunkStart = 20 + jsonChunkLength;
    uint32_t binaryChunkLength;
    memcpy(&binaryChunkLength, &rawBuffer[binaryChunkStart], sizeof(uint32_t));

    // extract binary chunk data (8 bytes after binary chunk header start)
    int binaryDataStart = binaryChunkStart + 8;
    std::vector<unsigned char> binaryBuffer(
        rawBuffer.begin() + binaryDataStart,
        rawBuffer.begin() + binaryDataStart + binaryChunkLength
    );

    vertices = ParseGLTF(data, binaryBuffer);

    return vertices;
}

std::vector<ModelVertex> ModelImporter::ParseGLTF(const nlohmann::json& data, const std::vector<unsigned char>& binaryBuffer)
{
    std::vector<ModelVertex> vertices;
    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec2> textureCoordinates;

    // positions
    int positionAccessorIndex = data["meshes"][0]["primitives"][0]["attributes"]["POSITION"].get<int>();
    auto positionAccessor = data["accessors"][positionAccessorIndex];
    int positionCount = positionAccessor["count"].get<int>();
    auto positionBufferView = data["bufferViews"][positionAccessor["bufferView"].get<int>()];
    int positionByteOffset = positionBufferView["byteOffset"].get<int>();
    int positionByteLength = positionBufferView["byteLength"].get<int>();

    for (int i = 0; i < positionByteLength; i += 12) {
        float x, y, z;
        memcpy(&x, &binaryBuffer[positionByteOffset + i], sizeof(float));
        memcpy(&y, &binaryBuffer[positionByteOffset + i + 4], sizeof(float));
        memcpy(&z, &binaryBuffer[positionByteOffset + i + 8], sizeof(float));
        positions.push_back({ x, y, z });
    }

    // normals
    int normalAccessorIndex = data["meshes"][0]["primitives"][0]["attributes"]["NORMAL"].get<int>();
    auto normalAccessor = data["accessors"][normalAccessorIndex];
    auto normalBufferView = data["bufferViews"][normalAccessor["bufferView"].get<int>()];
    int normalByteOffset = normalBufferView["byteOffset"].get<int>();
    int normalByteLength = normalBufferView["byteLength"].get<int>();

    for (int i = 0; i < normalByteLength; i += 12) {
        float x, y, z;
        memcpy(&x, &binaryBuffer[normalByteOffset + i], sizeof(float));
        memcpy(&y, &binaryBuffer[normalByteOffset + i + 4], sizeof(float));
        memcpy(&z, &binaryBuffer[normalByteOffset + i + 8], sizeof(float));
        normals.push_back({ x, y, z });
    }

    // texture coordinates
    int texCoAccessorIndex = data["meshes"][0]["primitives"][0]["attributes"]["TEXCOORD_0"].get<int>();
    auto texCoAccessor = data["accessors"][texCoAccessorIndex];
    auto texCoBufferView = data["bufferViews"][texCoAccessor["bufferView"].get<int>()];
    int texCoByteOffset = texCoBufferView["byteOffset"].get<int>();
    int texCoByteLength = texCoBufferView["byteLength"].get<int>();

    for (int i = 0; i < texCoByteLength; i += 8) {
        float u, v;
        memcpy(&u, &binaryBuffer[texCoByteOffset + i], sizeof(float));
        memcpy(&v, &binaryBuffer[texCoByteOffset + i + 4], sizeof(float));
        textureCoordinates.push_back({ u, v });
    }

    // indices
    int indicesAccessorIndex = data["meshes"][0]["primitives"][0]["indices"].get<int>();
    auto indicesAccessor = data["accessors"][indicesAccessorIndex];
    auto indicesBufferView = data["bufferViews"][indicesAccessor["bufferView"].get<int>()];
    int indicesByteOffset = indicesBufferView["byteOffset"].get<int>();
    int indicesByteLength = indicesBufferView["byteLength"].get<int>();

    for (int i = 0; i < indicesByteLength; i += 2) {
        uint16_t index;
        memcpy(&index, &binaryBuffer[indicesByteOffset + i], sizeof(uint16_t));
        indices.push_back(static_cast<unsigned int>(index));
    }

    for (int i = 0; i < positionCount; i++) {
        ModelVertex newVertex = { positions[i], normals[i], textureCoordinates[i] };
        vertices.push_back(newVertex);
    }

    return vertices;
}