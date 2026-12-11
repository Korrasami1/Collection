
#include "heightfield.h"

#include <iostream>
#include <stdint.h>
#include <vector>
#include <glm/glm.hpp>
#include <stb_image.h>
#include <Model.h>

using namespace glm;
using std::string;

HeightField::HeightField(void)
    : m_meshResolution(0)
    , m_vao(UINT32_MAX)
    , m_positionBuffer(UINT32_MAX)
    , m_uvBuffer(UINT32_MAX)
    , m_indexBuffer(UINT32_MAX)
    , m_numIndices(0)
    , m_texid_hf(UINT32_MAX)
    , m_texid_diffuse(UINT32_MAX)
    , m_heightFieldPath("")
    , m_diffuseTexturePath("")
{
	m_numVertices = 0;
}

void HeightField::loadHeightField(const std::string& heigtFieldPath)
{
	int width, height, components;
	stbi_set_flip_vertically_on_load(true);
	float* data = stbi_loadf(heigtFieldPath.c_str(), &width, &height, &components, 1);
	if(data == nullptr)
	{
		std::cout << "Failed to load image: " << heigtFieldPath << ".\n";
		return;
	}

	if(m_texid_hf == UINT32_MAX)
	{
		glGenTextures(1, &m_texid_hf);
	}
	glBindTexture(GL_TEXTURE_2D, m_texid_hf);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, width, height, 0, GL_RED, GL_FLOAT,
	             data); // just one component (float)

	m_heightFieldPath = heigtFieldPath;
	std::cout << "Successfully loaded heigh field texture: " << heigtFieldPath << ".\n";
}

void HeightField::loadDiffuseTexture(const std::string& diffusePath)
{
	int width, height, components;
	stbi_set_flip_vertically_on_load(true);
	uint8_t* data = stbi_load(diffusePath.c_str(), &width, &height, &components, 3);
	if(data == nullptr)
	{
		std::cout << "Failed to load image: " << diffusePath << ".\n";
		return;
	}

	if(m_texid_diffuse == UINT32_MAX)
	{
		glGenTextures(1, &m_texid_diffuse);
	}

	glBindTexture(GL_TEXTURE_2D, m_texid_diffuse);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data); // plain RGB
	glGenerateMipmap(GL_TEXTURE_2D);

	std::cout << "Successfully loaded diffuse texture: " << diffusePath << ".\n";
}


void HeightField::generateMesh(int tesselation)
{
	float scale = 500.0f;

	// Create a handle for the vertex array object
	glGenVertexArrays(1, &m_vao);
	// Set it as current, i.e., related calls will affect this object
	glBindVertexArray(m_vao);

	// generate a mesh in range -1 to 1 in x and z
	// (y is 0 but will be altered in height field vertex shader)

	std::vector<float> positionList;
	std::vector<float> texcoordList;

	for (int xPos = -tesselation / 2; xPos < tesselation / 2; xPos++)
	{
		for (int zPos = -tesselation / 2; zPos < tesselation / 2; zPos++)
		{
			float tileWidth = scale / (float)tesselation;
			float x = (xPos * scale) / (float)tesselation;
			float z = (zPos * scale) / (float)tesselation;
			//Triangle 1
			//Bottom left
			positionList.push_back(x);
			positionList.push_back(0);
			positionList.push_back(z);

			//Top left
			positionList.push_back(x);
			positionList.push_back(0);
			positionList.push_back(z + tileWidth);

			//Top right
			positionList.push_back(x + tileWidth);
			positionList.push_back(0);
			positionList.push_back(z + tileWidth);

			//Top right
			positionList.push_back(x + tileWidth);
			positionList.push_back(0);
			positionList.push_back(z + tileWidth);

			//Bottom right
			positionList.push_back(x + tileWidth);
			positionList.push_back(0);
			positionList.push_back(z);

			//Bottom left
			positionList.push_back(x);
			positionList.push_back(0);
			positionList.push_back(z);

			float texcoordx = (xPos + (float)tesselation / 2) / (float)tesselation;
			float texcoordy = (zPos + (float)tesselation / 2) / (float)tesselation;
			float texTileWidth = 1.0f / (float)tesselation;

			texcoordList.push_back(texcoordx);
			texcoordList.push_back(texcoordy);
			texcoordList.push_back(texcoordx);
			texcoordList.push_back(texcoordy + texTileWidth);
			texcoordList.push_back(texcoordx + texTileWidth);
			texcoordList.push_back(texcoordy + texTileWidth);

			texcoordList.push_back(texcoordx + texTileWidth);
			texcoordList.push_back(texcoordy + texTileWidth);
			texcoordList.push_back(texcoordx + texTileWidth);
			texcoordList.push_back(texcoordy);
			texcoordList.push_back(texcoordx);
			texcoordList.push_back(texcoordy);

			m_numVertices += 6;
		}

	}

	glGenBuffers(1, &m_positionBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, m_positionBuffer);
	glBufferData(GL_ARRAY_BUFFER, positionList.size() * sizeof(float), &positionList[0], GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, false /*normalized*/, 0 /*stride*/, 0 /*offset*/);
	glEnableVertexAttribArray(0);

	glGenBuffers(1, &m_texcoordBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, m_texcoordBuffer);
	glBufferData(GL_ARRAY_BUFFER, texcoordList.size() * sizeof(float), &texcoordList[0], GL_STATIC_DRAW);
	glVertexAttribPointer(2, 2, GL_FLOAT, false /*normalized*/, 0 /*stride*/, 0 /*offset*/);
	glEnableVertexAttribArray(2);
}

void HeightField::submitTriangles(void)
{
	if(m_vao == UINT32_MAX)
	{
		std::cout << "No vertex array is generated, cannot draw anything.\n";
		return;
	}

	// Bind the vertex array object that contains all the vertex data.
	glBindVertexArray(m_vao);

	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, Magnification(mag));
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, Minification(mini));
	//glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, m_texid_diffuse);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, m_texid_hf);

	//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	// Submit triangles from currently bound vertex array object.
	glDrawArrays(GL_TRIANGLES, 0, m_numVertices);

	//glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

}