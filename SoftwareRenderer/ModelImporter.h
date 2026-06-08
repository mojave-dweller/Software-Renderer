#pragma once

#include <string>
#include <vector>

#include "SRMath.h"
#include "json.hpp"

enum class ModelFormat { OBJ, GLTF, GLB, UNKNOWN };

class ModelImporter
{
public:
	ModelImporter(const std::string& path);
	~ModelImporter();

	std::vector<ModelVertex> GetVertices() const;
	std::vector<unsigned int> GetIndices() const;
private:
	std::vector<ModelVertex> vertices;
	std::vector<unsigned int> indices;

	std::vector<ModelVertex> ImportOBJ(const std::string& path);
	std::vector<ModelVertex> ImportGLTF(const std::string& path);
	std::vector<ModelVertex> ImportGLB(const std::string& path);

	std::vector<ModelVertex> ParseGLTF(const nlohmann::json& data, const std::vector<unsigned char>& binaryBuffer);
};