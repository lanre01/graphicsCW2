#pragma once

#include <algorithm>



#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

struct Vertex {
    glm::vec4 position;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct Material {
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
    float opacity;
    std::string diffuse_texname;
    std::string normal_texname;
    std::string specular_texname;
};

struct Triangle {
    Vertex v1, v2, v3;
    Material material;
    bool reflect;
    int primID;
};

std::string get_directory(const std::string& path) {
    size_t found = path.find_last_of("/\\");
    if (found != std::string::npos) {
        return path.substr(0, found);
    }
    return "";
}

struct MaterialGroup {
    Material material;
    std::vector<Triangle> tris;
};


int obj_parse(const std::string& filename, std::vector<Triangle>* io_tris,
    std::map<std::string, Material>* materials_out = nullptr, 
    std::vector<MaterialGroup>* material_groups_out = nullptr)
{
    // Get the directory path from the filename
    std::string base_dir = get_directory(filename);
    if (!base_dir.empty()) {
        base_dir += "/";
    }

    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;
    std::unordered_map<std::string, MaterialGroup> material_groups_map;

    // Load OBJ and MTL files
    bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err,
        filename.c_str(), base_dir.empty() ? nullptr : base_dir.c_str());

    if (!warn.empty()) {
        std::cout << "WARN: " << warn << std::endl;
    }

    if (!err.empty()) {
        std::cerr << "ERR: " << err << std::endl;
    }

    if (!ret) {
        throw std::runtime_error("Failed to load OBJ file: " + filename);
    }

    

    // Convert materials to our format
    std::map<std::string, Material> material_map;
    for (const auto& mtl : materials) {
        Material m;
        m.ambient = glm::vec3(mtl.ambient[0], mtl.ambient[1], mtl.ambient[2]);
        m.diffuse = glm::vec3(mtl.diffuse[0], mtl.diffuse[1], mtl.diffuse[2]);
        m.specular = glm::vec3(mtl.specular[0], mtl.specular[1], mtl.specular[2]);
        m.shininess = mtl.shininess;
        m.opacity = mtl.dissolve;
        m.diffuse_texname = mtl.diffuse_texname;
        m.normal_texname = mtl.normal_texname;
        m.specular_texname = mtl.specular_texname;
        material_map[mtl.name] = m;
    }

    // If no materials, create a default one
    if (material_map.empty()) {
        Material default_mtl;
        default_mtl.diffuse = glm::vec3(0.0f, 0.0f, 0.0f);
        default_mtl.ambient = glm::vec3(0.0f, 0.0f, 0.0f);
        default_mtl.specular = glm::vec3(0.0f, 0.0f, 0.0f);
        default_mtl.shininess = 0.0f;
        default_mtl.opacity = 1.0f;
        material_map["default"] = default_mtl;
    }

    // Output materials if requested
    if (materials_out) {
        *materials_out = material_map;
    }

  

    // For each shape
    for (const auto& shape : shapes) {
        size_t index_offset = 0;

        // For each face
        for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) {
            size_t fv = size_t(shape.mesh.num_face_vertices[f]);
            if (fv != 3) {
                // Skip non-triangle faces
                index_offset += fv;
                continue;
            }

            Triangle tri;
            tri.primID = static_cast<int>(io_tris->size());
            tri.reflect = false;

            // Get material for this face
            int material_id = shape.mesh.material_ids[f];
            const auto& material = material_id >= 0 ?
                material_map[materials[material_id].name] :
                material_map.begin()->second;

            tri.material = material;

            // For each vertex of the face
            for (size_t v = 0; v < fv; v++) {
                tinyobj::index_t idx = shape.mesh.indices[index_offset + v];
                Vertex vertex;

                // Position
                vertex.position = glm::vec4(
                    attrib.vertices[3 * size_t(idx.vertex_index) + 0],
                    attrib.vertices[3 * size_t(idx.vertex_index) + 1],
                    attrib.vertices[3 * size_t(idx.vertex_index) + 2],
                    1.0f
                );

                // Normal
                if (idx.normal_index >= 0) {
                    vertex.normal = glm::vec3(
                        attrib.normals[3 * size_t(idx.normal_index) + 0],
                        attrib.normals[3 * size_t(idx.normal_index) + 1],
                        attrib.normals[3 * size_t(idx.normal_index) + 2]
                    );
                }
                else {
                    vertex.normal = glm::vec3(0.0f, 0.0f, 0.0f);
                }

                // Texture coordinate
                if (idx.texcoord_index >= 0) {
                    vertex.texCoord = glm::vec2(
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 0],
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 1]
                    );
                    // std::cout << vertex.texCoord[0] << "," << vertex.texCoord[1] << std::endl;
                }
                else {
                    vertex.texCoord = glm::vec2(0.0f, 0.0f);
                }

                // Color (from vertex color if available, otherwise from material)
                if (idx.vertex_index >= 0 && attrib.colors.size() > 0) {
                    vertex.color = glm::vec3(
                        attrib.colors[3 * size_t(idx.vertex_index) + 0],
                        attrib.colors[3 * size_t(idx.vertex_index) + 1],
                        attrib.colors[3 * size_t(idx.vertex_index) + 2]
                    );
                    
                }
                else {
                    vertex.color = material.diffuse;
                }

                
                switch (v)
                {
                case 0: tri.v1 = vertex; break;
                case 1: tri.v2 = vertex; break;
                case 2: tri.v3 = vertex; break;
                }

                
               
            }

            std::string material_name = (material_id >= 0) ?
                materials[material_id].name : "default";


            if (!material_groups_map.count(material_name)) {
                MaterialGroup group;
                group.material = material;
                material_groups_map[material_name] = group;
            }
            material_groups_map[material_name].tris.push_back(tri);

            io_tris->push_back(tri);
            index_offset += fv;
        }

    }

    if (material_groups_out) {
        for (auto& [name, group] : material_groups_map) {
            material_groups_out->push_back(std::move(group));
        }
    }

    printf("Successfully parsed %s and read %zu triangles\n", filename.c_str(), io_tris->size());
    return 0;
}


struct Light
{
    glm::vec3 pos;
    glm::vec3 dir;
    glm::vec3 col;
    float disperseAngle;  // in degrees
    void init(glm::vec3 pos, glm::vec3 dir, glm::vec3 col, float disperseAngle = 90.f)
    {
        this->pos = pos;
        this->dir = dir;
        this->col = col;
        this->disperseAngle = disperseAngle;
    }
    void updateLightPos(glm::vec3 newPos)
    {
        this->pos = newPos;
    }

    void updateLightDir(glm::vec3 newDir)
    {
        dir = newDir;
    }
};

void printObject(glm::vec3 p)
{
    std::cout << p.x << "," << p.y << "," << p.z << std::endl;
}

void printObject(glm::mat4 p)
{
    for (int i = 0; i < p.length(); i++)
    {
        printObject(p[0]);
    }
    
}