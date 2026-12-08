#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "mesh.h"
#include "shader.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

inline std::string fileNameOnly(std::string p)
{
    std::replace(p.begin(), p.end(), '\\', '/');
    size_t slash = p.find_last_of('/');
    return (slash == std::string::npos) ? p : p.substr(slash + 1);
}

// Uploads raw pixels (n = 1..4 channels) as an OpenGL texture and returns its id.
inline unsigned int uploadTexture(const unsigned char* data, int width, int height, int n)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    GLenum format = GL_RGBA;
    if (n == 1)      format = GL_RED;
    else if (n == 2) format = GL_RG;
    else if (n == 3) format = GL_RGB;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    if (n == 1) { GLint s[] = { GL_RED, GL_RED, GL_RED, GL_ONE };   glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, s); } // grey image -> r=g=b
    if (n == 2) { GLint s[] = { GL_RED, GL_RED, GL_RED, GL_GREEN }; glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, s); }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return textureID;
}

inline unsigned int missingTexture()
{
    const unsigned char magenta[3] = { 255, 0, 255 };
    return uploadTexture(magenta, 1, 1, 3);
}

inline unsigned int TextureFromMemory(const unsigned char* bytes, int length)
{
    int w, h, n;
    unsigned char* data = stbi_load_from_memory(bytes, length, &w, &h, &n, 0);
    if (!data) { std::cerr << "Embedded texture failed to decode\n"; return missingTexture(); }
    unsigned int id = uploadTexture(data, w, h, n);
    stbi_image_free(data);
    return id;
}

// Texture from an image file. 'directory' is the model's folder (may be empty).
inline unsigned int TextureFromFile(const char* path, const std::string& directory)
{
    std::string p = path;
    std::replace(p.begin(), p.end(), '\\', '/');
    std::string dir = directory.empty() ? "" : directory + "/";

    std::vector<std::string> tries = {
        dir + p, p, dir + fileNameOnly(p),
        dir + "textures/" + fileNameOnly(p), dir + "../textures/" + fileNameOnly(p)
    };
    for (const std::string& f : tries)
    {
        int w, h, n;
        unsigned char* data = stbi_load(f.c_str(), &w, &h, &n, 0);
        if (data)
        {
            unsigned int id = uploadTexture(data, w, h, n);
            stbi_image_free(data);
            return id;
        }
    }
    std::cerr << "Texture failed to load: " << path << "  (looked next to the model and in textures/)\n";
    return missingTexture();
}


class Model {
public:
    std::vector<Texture> textures_loaded;   
    std::vector<Mesh>    meshes;
    std::string directory;

    bool loaded = false;                                                        
    glm::vec3 boundsMin{  std::numeric_limits<float>::max() };                  
    glm::vec3 boundsMax{ -std::numeric_limits<float>::max() };                  

    Model(const std::string& path) { loadModel(path); }

    void Draw(Shader& shader)
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

private:
    void loadModel(const std::string& path)
    {
        Assimp::Importer importer;
      
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cerr << "ERROR::ASSIMP:: could not load '" << path << "'  " << importer.GetErrorString() << std::endl;
            return;
        }
        size_t slash = path.find_last_of("/\\");
        directory = (slash == std::string::npos) ? std::string(".") : path.substr(0, slash);

        processNode(scene->mRootNode, scene);
        loaded = !meshes.empty();
    }
    void processNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene);
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);

            boundsMin = glm::min(boundsMin, vertex.Position);   
            boundsMax = glm::max(boundsMax, vertex.Position);

            if (mesh->HasNormals())
                vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            else
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);

            // Assimp allows 8 UV sets; we only use the first one
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);

            vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
            auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse", scene);
            if (diffuseMaps.empty())   
                diffuseMaps = loadMaterialTextures(material, aiTextureType_BASE_COLOR, "texture_diffuse", scene);
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

            auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular", scene);
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName, const aiScene* scene)
    {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);

            bool alreadyLoaded = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (std::strcmp(textures_loaded[j].path.c_str(), str.C_Str()) == 0 && textures_loaded[j].type == typeName)
                {
                    textures.push_back(textures_loaded[j]);
                    alreadyLoaded = true;
                    break;
                }
            }
            if (!alreadyLoaded)
            {
                Texture texture;
                if (const aiTexture* emb = scene->GetEmbeddedTexture(str.C_Str()))
                {
                    if (emb->mHeight == 0)   // compressed (png/jpg) bytes
                        texture.id = TextureFromMemory(reinterpret_cast<const unsigned char*>(emb->pcData), (int)emb->mWidth);
                    else                     // raw texels (stored b,g,r,a)
                    {
                        std::vector<unsigned char> rgba(emb->mWidth * emb->mHeight * 4);
                        for (unsigned int k = 0; k < emb->mWidth * emb->mHeight; k++)
                        {
                            rgba[k * 4 + 0] = emb->pcData[k].r; rgba[k * 4 + 1] = emb->pcData[k].g;
                            rgba[k * 4 + 2] = emb->pcData[k].b; rgba[k * 4 + 3] = emb->pcData[k].a;
                        }
                        texture.id = uploadTexture(rgba.data(), (int)emb->mWidth, (int)emb->mHeight, 4);
                    }
                }
                else
                    texture.id = TextureFromFile(str.C_Str(), directory);

                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};
#endif
