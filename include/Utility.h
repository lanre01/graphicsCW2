#pragma once

#include <algorithm>



#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

struct Vertex {
    glm::vec4 position;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

struct Material {
    int id;  // Material ID (index into materials vector)
    std::string name;  // Material name from usemtl/newmtl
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
    return (found != std::string::npos) ? path.substr(0, found) : "";
}

struct MaterialGroup {
    Material material;
    std::vector<Triangle> tris;
};

int obj_parse(const std::string& filename,
    std::vector<Triangle>* io_tris,
    std::map<std::string, Material>* materials_out = nullptr,
    std::vector<MaterialGroup>* material_groups_out = nullptr) {

    std::string base_dir = get_directory(filename);
    if (!base_dir.empty()) base_dir += "/";

    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;
    std::unordered_map<std::string, MaterialGroup> material_groups_map;

    bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err,
        filename.c_str(),
        base_dir.empty() ? nullptr : base_dir.c_str());

    if (!warn.empty()) std::cout << "WARN: " << warn << std::endl;
    if (!err.empty()) std::cerr << "ERR: " << err << std::endl;
    if (!ret) throw std::runtime_error("Failed to load OBJ file: " + filename);

    // Convert materials to our format
    std::map<std::string, Material> material_map;
    for (int i = 0; i < materials.size(); i++) {
        const auto& mtl = materials[i];
        Material m;
        m.id = i;  // Store the material ID
        m.name = mtl.name;  // Store the material name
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

    // Create default material if none exist
    if (material_map.empty()) {
        Material default_mtl;
        default_mtl.id = -1;
        default_mtl.name = "default";
        default_mtl.diffuse = glm::vec3(0.8f, 0.8f, 0.8f);
        default_mtl.ambient = glm::vec3(0.2f, 0.2f, 0.2f);
        default_mtl.specular = glm::vec3(0.0f, 0.0f, 0.0f);
        default_mtl.shininess = 0.0f;
        default_mtl.opacity = 1.0f;
        material_map["default"] = default_mtl;
    }

    if (materials_out) *materials_out = material_map;

    // Process shapes
    for (const auto& shape : shapes) {
        size_t index_offset = 0;

        for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) {
            size_t fv = shape.mesh.num_face_vertices[f];
            if (fv != 3) {
                index_offset += fv;
                continue;
            }

            Triangle tri;
            tri.primID = static_cast<int>(io_tris->size());
            tri.reflect = false;

            // Get material for this face
            int material_id = shape.mesh.material_ids[f];
            Material material;

            if (material_id >= 0 && material_id < materials.size()) {
                material = material_map[materials[material_id].name];
            }
            else {
                material = material_map.begin()->second;
            }
            tri.material = material;

            // Process vertices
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
                vertex.normal = (idx.normal_index >= 0) ?
                    glm::vec3(
                        attrib.normals[3 * size_t(idx.normal_index) + 0],
                        attrib.normals[3 * size_t(idx.normal_index) + 1],
                        attrib.normals[3 * size_t(idx.normal_index) + 2]
                    ) : glm::vec3(0.0f);

                // Texture coordinate
                vertex.texCoord = (idx.texcoord_index >= 0) ?
                    glm::vec2(
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 0],
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 1]
                    ) : glm::vec2(0.0f);

                // Color
                vertex.color = (idx.vertex_index >= 0 && !attrib.colors.empty()) ?
                    glm::vec3(
                        attrib.colors[3 * size_t(idx.vertex_index) + 0],
                        attrib.colors[3 * size_t(idx.vertex_index) + 1],
                        attrib.colors[3 * size_t(idx.vertex_index) + 2]
                    ) : material.diffuse;

                // Assign to triangle vertices
                switch (v) {
                case 0: tri.v1 = vertex; break;
                case 1: tri.v2 = vertex; break;
                case 2: tri.v3 = vertex; break;
                }
            }

            // Calculate tangent/bitangent if needed
            if (tri.v1.texCoord != tri.v2.texCoord && tri.v1.texCoord != tri.v3.texCoord) {
                glm::vec3 edge1 = glm::vec3(tri.v2.position - tri.v1.position);
                glm::vec3 edge2 = glm::vec3(tri.v3.position - tri.v1.position);
                glm::vec2 deltaUV1 = tri.v2.texCoord - tri.v1.texCoord;
                glm::vec2 deltaUV2 = tri.v3.texCoord - tri.v1.texCoord;

                float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
                glm::vec3 tangent, bitangent;

                tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
                tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
                tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
                tangent = glm::normalize(tangent);

                bitangent.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
                bitangent.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
                bitangent.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);
                bitangent = glm::normalize(bitangent);

                tri.v1.tangent = tri.v2.tangent = tri.v3.tangent = tangent;
                tri.v1.bitangent = tri.v2.bitangent = tri.v3.bitangent = bitangent;
            }

            // Store in material groups
            std::string material_name = material.name;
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

    printf("Successfully parsed %s: %zu triangles, %zu materials\n",
        filename.c_str(), io_tris->size(), material_map.size());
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


int obj_parse2(const std::string& filename,
    std::vector<Triangle>* io_tris,
    std::map<std::string, Material>* materials_out = nullptr,
    std::vector<MaterialGroup>* material_groups_out = nullptr) {

    std::string base_dir = get_directory(filename);
    if (!base_dir.empty()) base_dir += "/";

    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    // Force tinyobjloader to preserve material names even without MTL file
    bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err,
        filename.c_str(),
        base_dir.empty() ? nullptr : base_dir.c_str(),
        /* triangulate */ true,
        /* default vertex colors */ false);

    if (!warn.empty()) std::cout << "WARN: " << warn << std::endl;
    if (!err.empty()) std::cerr << "ERR: " << err << std::endl;
    if (!ret) throw std::runtime_error("Failed to load OBJ file: " + filename);

    // Create material map preserving all usemtl names
    std::map<std::string, Material> material_map;
    std::unordered_map<std::string, MaterialGroup> material_groups_map;

    // First pass: Create entries for all materials referenced in the OBJ
    for (const auto& shape : shapes) {
        for (int material_id : shape.mesh.material_ids) {
            if (material_id >= 0 && material_id < materials.size()) {
                const std::string& name = materials[material_id].name;
                if (material_map.find(name) == material_map.end()) {
                    Material m;
                    m.id = material_id;
                    m.name = name;
                    // Assign some default values
                    m.diffuse = glm::vec3(0.8f, 0.8f, 0.8f);
                    m.ambient = glm::vec3(0.2f, 0.2f, 0.2f);
                    m.specular = glm::vec3(0.0f, 0.0f, 0.0f);
                    m.shininess = 0.0f;
                    m.opacity = 1.0f;
                    material_map[name] = m;
                }
            }
        }
    }

    // If no materials found, create default
    if (material_map.empty()) {
        Material default_mtl;
        default_mtl.id = -1;
        default_mtl.name = "default";
        default_mtl.diffuse = glm::vec3(0.8f, 0.8f, 0.8f);
        default_mtl.ambient = glm::vec3(0.2f, 0.2f, 0.2f);
        default_mtl.specular = glm::vec3(0.0f, 0.0f, 0.0f);
        default_mtl.shininess = 0.0f;
        default_mtl.opacity = 1.0f;
        material_map["default"] = default_mtl;
    }

    // Process shapes and triangles
    for (const auto& shape : shapes) {
        size_t index_offset = 0;

        for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) {
            size_t fv = shape.mesh.num_face_vertices[f];
            if (fv != 3) {
                index_offset += fv;
                continue;
            }

            Triangle tri;
            tri.primID = static_cast<int>(io_tris->size());
            tri.reflect = false;

            // Get material for this face
            int material_id = shape.mesh.material_ids[f];
            Material material;
            std::string material_name;

            if (material_id >= 0 && material_id < materials.size()) {
                material_name = materials[material_id].name;
                if (material_map.find(material_name) != material_map.end()) {
                    material = material_map[material_name];
                }
                else {
                    material = material_map.begin()->second;
                }
            }
            else {
                material = material_map.begin()->second;
                material_name = material.name;
            }
            tri.material = material;

            // Process vertices... (keep your existing vertex processing code)
            // Process vertices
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
                vertex.normal = (idx.normal_index >= 0) ?
                    glm::vec3(
                        attrib.normals[3 * size_t(idx.normal_index) + 0],
                        attrib.normals[3 * size_t(idx.normal_index) + 1],
                        attrib.normals[3 * size_t(idx.normal_index) + 2]
                    ) : glm::vec3(0.0f);

                // Texture coordinate
                vertex.texCoord = (idx.texcoord_index >= 0) ?
                    glm::vec2(
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 0],
                        attrib.texcoords[2 * size_t(idx.texcoord_index) + 1]
                    ) : glm::vec2(0.0f);

                // Color
                vertex.color = (idx.vertex_index >= 0 && !attrib.colors.empty()) ?
                    glm::vec3(
                        attrib.colors[3 * size_t(idx.vertex_index) + 0],
                        attrib.colors[3 * size_t(idx.vertex_index) + 1],
                        attrib.colors[3 * size_t(idx.vertex_index) + 2]
                    ) : material.diffuse;

                // Assign to triangle vertices
                switch (v) {
                case 0: tri.v1 = vertex; break;
                case 1: tri.v2 = vertex; break;
                case 2: tri.v3 = vertex; break;
                }
            }

            // Calculate tangent/bitangent if needed
            if (tri.v1.texCoord != tri.v2.texCoord && tri.v1.texCoord != tri.v3.texCoord) {
                glm::vec3 edge1 = glm::vec3(tri.v2.position - tri.v1.position);
                glm::vec3 edge2 = glm::vec3(tri.v3.position - tri.v1.position);
                glm::vec2 deltaUV1 = tri.v2.texCoord - tri.v1.texCoord;
                glm::vec2 deltaUV2 = tri.v3.texCoord - tri.v1.texCoord;

                float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
                glm::vec3 tangent, bitangent;

                tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
                tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
                tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
                tangent = glm::normalize(tangent);

                bitangent.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
                bitangent.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
                bitangent.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);
                bitangent = glm::normalize(bitangent);

                tri.v1.tangent = tri.v2.tangent = tri.v3.tangent = tangent;
                tri.v1.bitangent = tri.v2.bitangent = tri.v3.bitangent = bitangent;
            }

            // Store in material groups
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

    // Output results
    if (materials_out) *materials_out = material_map;

    if (material_groups_out) {
        material_groups_out->clear();
        for (auto& [name, group] : material_groups_map) {
            material_groups_out->push_back(std::move(group));
        }
    }

    printf("Loaded %s with %zu triangles in %zu material groups\n",
        filename.c_str(), io_tris->size(), material_groups_map.size());
    printf("Material groups:\n");
    for (const auto& [name, _] : material_groups_map) {
        printf("  - %s\n", name.c_str());
    }

    return 0;
}

