#include "GltfAsset.hpp"

#define CGLTF_IMPLEMENTATION
#include "../../third_party/cgltf/cgltf.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

GltfAssetSummary::GltfAssetSummary()
    : nodeCount(0), meshCount(0), primitiveCount(0), materialCount(0),
      textureCount(0), imageCount(0), animationCount(0), skinCount(0),
      hasPosition(false), hasNormal(false), hasTexcoord0(false),
      hasAdditionalTexcoords(false), hasMorphTargets(false),
      hasDracoCompression(false), hasAlphaMask(false), hasAlphaOpaque(false),
      hasMultipleAlphaCutoffs(false), alphaCutoff(0.5f), hasAlphaBlend(false),
      hasExternalBuffers(false), hasExternalImages(false) {}

void GltfEmbeddedImageData::clear() {
    mimeType.clear();
    bytes.clear();
}

void GltfStaticMeshData::clear() {
    vertices.clear();
    indices.clear();
    primitives.clear();
}

static void setError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Unknown glTF error");
}

static const char* resultMessage(cgltf_result result) {
    switch (result) {
        case cgltf_result_data_too_short: return "GLB data is too short";
        case cgltf_result_unknown_format: return "Unknown GLB format";
        case cgltf_result_invalid_json: return "GLB JSON chunk is invalid";
        case cgltf_result_invalid_gltf: return "glTF structure is invalid";
        case cgltf_result_invalid_options: return "glTF parser options are invalid";
        case cgltf_result_out_of_memory: return "Not enough memory to parse GLB";
        case cgltf_result_success: return "Success";
        default: return "GLB parser failed";
    }
}

static cgltf_data* parseValidatedGlb(const void* bytes, std::size_t byteCount,
                                     char* error, std::size_t errorCapacity) {
    if (!bytes) {
        setError(error, errorCapacity, "GLB input is required");
        return nullptr;
    }
    cgltf_options options = {};
    options.type = cgltf_file_type_glb;
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, byteCount, &data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, resultMessage(result));
        return nullptr;
    }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, resultMessage(result));
        cgltf_free(data);
        return nullptr;
    }
    result = cgltf_validate(data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, resultMessage(result));
        cgltf_free(data);
        return nullptr;
    }
    return data;
}

static void summarize(const cgltf_data* data, GltfAssetSummary* summary) {
    summary->nodeCount = data->nodes_count;
    summary->meshCount = data->meshes_count;
    summary->materialCount = data->materials_count;
    summary->textureCount = data->textures_count;
    summary->imageCount = data->images_count;
    summary->animationCount = data->animations_count;
    summary->skinCount = data->skins_count;
    for (cgltf_size i = 0; i < data->buffers_count; ++i)
        if (data->buffers[i].uri) summary->hasExternalBuffers = true;
    for (cgltf_size i = 0; i < data->images_count; ++i)
        if (data->images[i].uri) summary->hasExternalImages = true;
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const cgltf_material& material = data->materials[i];
        if (material.alpha_mode == cgltf_alpha_mode_mask) {
            if (!summary->hasAlphaMask) summary->alphaCutoff = material.alpha_cutoff;
            else if (std::fabs(summary->alphaCutoff - material.alpha_cutoff) > 0.00001f)
                summary->hasMultipleAlphaCutoffs = true;
            summary->hasAlphaMask = true;
        } else if (material.alpha_mode == cgltf_alpha_mode_blend) {
            summary->hasAlphaBlend = true;
        } else {
            summary->hasAlphaOpaque = true;
        }
    }
    for (cgltf_size i = 0; i < data->meshes_count; ++i) {
        const cgltf_mesh& mesh = data->meshes[i];
        for (cgltf_size p = 0; p < mesh.primitives_count; ++p) {
            const cgltf_primitive& primitive = mesh.primitives[p];
            ++summary->primitiveCount;
            if (primitive.targets_count > 0) summary->hasMorphTargets = true;
            if (primitive.has_draco_mesh_compression) summary->hasDracoCompression = true;
            for (cgltf_size a = 0; a < primitive.attributes_count; ++a) {
                const cgltf_attribute& attribute = primitive.attributes[a];
                if (attribute.type == cgltf_attribute_type_position)
                    summary->hasPosition = true;
                else if (attribute.type == cgltf_attribute_type_normal)
                    summary->hasNormal = true;
                else if (attribute.type == cgltf_attribute_type_texcoord) {
                    if (attribute.index == 0) summary->hasTexcoord0 = true;
                    else summary->hasAdditionalTexcoords = true;
                }
            }
        }
    }
}

bool inspectGlb(const void* bytes, std::size_t byteCount,
                GltfAssetSummary* summary, char* error, std::size_t errorCapacity) {
    if (summary) *summary = GltfAssetSummary();
    setError(error, errorCapacity, "");
    if (!summary) {
        setError(error, errorCapacity, "Summary output is required");
        return false;
    }
    cgltf_data* data = parseValidatedGlb(bytes, byteCount, error, errorCapacity);
    if (!data) return false;
    summarize(data, summary);
    cgltf_free(data);
    return true;
}

bool loadGlbEmbeddedImage(const void* bytes, std::size_t byteCount,
                          std::size_t imageIndex, GltfEmbeddedImageData* image,
                          char* error, std::size_t errorCapacity) {
    if (image) image->clear();
    setError(error, errorCapacity, "");
    if (!image) {
        setError(error, errorCapacity, "Image output is required");
        return false;
    }
    cgltf_data* data = parseValidatedGlb(bytes, byteCount, error, errorCapacity);
    if (!data) return false;
    if (imageIndex >= data->images_count) {
        setError(error, errorCapacity, "GLB image index is out of range");
        cgltf_free(data);
        return false;
    }
    const cgltf_image& source = data->images[imageIndex];
    if (source.uri) {
        setError(error, errorCapacity, "External image URIs are not supported");
        cgltf_free(data);
        return false;
    }
    if (!source.buffer_view || !source.buffer_view->buffer) {
        setError(error, errorCapacity, "GLB image has no embedded buffer view");
        cgltf_free(data);
        return false;
    }
    if (!source.mime_type ||
        (std::strcmp(source.mime_type, "image/png") != 0 &&
         std::strcmp(source.mime_type, "image/jpeg") != 0)) {
        setError(error, errorCapacity, "Only embedded PNG and JPEG images are supported");
        cgltf_free(data);
        return false;
    }
    const cgltf_buffer_view* view = source.buffer_view;
    const cgltf_buffer* buffer = view->buffer;
    if (view->offset > buffer->size || view->size > buffer->size - view->offset) {
        setError(error, errorCapacity, "Embedded image buffer view is out of bounds");
        cgltf_free(data);
        return false;
    }
    if (view->size == 0 || (!view->data && !buffer->data)) {
        setError(error, errorCapacity, "Embedded image data is empty or unavailable");
        cgltf_free(data);
        return false;
    }
    const unsigned char* sourceBytes = view->data
        ? static_cast<const unsigned char*>(view->data)
        : static_cast<const unsigned char*>(buffer->data) + view->offset;
    image->mimeType = source.mime_type;
    image->bytes.assign(sourceBytes, sourceBytes + view->size);
    cgltf_free(data);
    return true;
}

static void transformPosition(const cgltf_float* m, const float* in, float* out) {
    out[0] = m[0] * in[0] + m[4] * in[1] + m[8]  * in[2] + m[12];
    out[1] = m[1] * in[0] + m[5] * in[1] + m[9]  * in[2] + m[13];
    out[2] = m[2] * in[0] + m[6] * in[1] + m[10] * in[2] + m[14];
}

static void transformNormal(const cgltf_float* m, const float* in, float* out) {
    const float a00=m[0], a01=m[4], a02=m[8];
    const float a10=m[1], a11=m[5], a12=m[9];
    const float a20=m[2], a21=m[6], a22=m[10];
    const float c00=a11*a22-a12*a21, c01=a12*a20-a10*a22, c02=a10*a21-a11*a20;
    const float c10=a02*a21-a01*a22, c11=a00*a22-a02*a20, c12=a01*a20-a00*a21;
    const float c20=a01*a12-a02*a11, c21=a02*a10-a00*a12, c22=a00*a11-a01*a10;
    const float det=a00*c00+a01*c01+a02*c02;
    if (std::fabs(det) < 0.000001f) {
        out[0]=in[0]; out[1]=in[1]; out[2]=in[2];
    } else {
        const float inv=1.0f/det;
        out[0]=(c00*in[0]+c01*in[1]+c02*in[2])*inv;
        out[1]=(c10*in[0]+c11*in[1]+c12*in[2])*inv;
        out[2]=(c20*in[0]+c21*in[1]+c22*in[2])*inv;
    }
    const float length=std::sqrt(out[0]*out[0]+out[1]*out[1]+out[2]*out[2]);
    if (length > 0.000001f) {
        out[0]/=length; out[1]/=length; out[2]/=length;
    }
}

static bool appendPrimitive(const cgltf_data* data, const cgltf_node* node,
                            const cgltf_primitive& primitive,
                            GltfStaticMeshData* output,
                            char* error, std::size_t errorCapacity) {
    if (primitive.type != cgltf_primitive_type_triangles) {
        setError(error, errorCapacity, "Only triangle-list primitives are supported");
        return false;
    }
    const cgltf_accessor* positions =
        cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
    const cgltf_accessor* normals =
        cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
    const cgltf_accessor* texcoords =
        cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0);
    if (!positions || positions->type != cgltf_type_vec3 || positions->count == 0) {
        setError(error, errorCapacity, "Primitive is missing a valid POSITION VEC3 accessor");
        return false;
    }
    if (normals && (normals->type != cgltf_type_vec3 || normals->count != positions->count)) {
        setError(error, errorCapacity, "NORMAL accessor does not match POSITION count");
        return false;
    }
    if (texcoords && (texcoords->type != cgltf_type_vec2 || texcoords->count != positions->count)) {
        setError(error, errorCapacity, "TEXCOORD_0 accessor does not match POSITION count");
        return false;
    }
    if (positions->count > static_cast<cgltf_size>(
            std::numeric_limits<unsigned int>::max() - output->vertices.size())) {
        setError(error, errorCapacity, "GLB mesh exceeds supported vertex index range");
        return false;
    }
    const cgltf_size positionFloats = positions->count * 3;
    std::vector<float> positionData(positionFloats);
    if (cgltf_accessor_unpack_floats(positions, positionData.data(), positionFloats) != positionFloats) {
        setError(error, errorCapacity, "Could not decode POSITION accessor data");
        return false;
    }
    std::vector<float> normalData;
    if (normals) {
        normalData.resize(normals->count * 3);
        if (cgltf_accessor_unpack_floats(normals, normalData.data(), normalData.size()) != normalData.size()) {
            setError(error, errorCapacity, "Could not decode NORMAL accessor data");
            return false;
        }
    }
    std::vector<float> uvData;
    if (texcoords) {
        uvData.resize(texcoords->count * 2);
        if (cgltf_accessor_unpack_floats(texcoords, uvData.data(), uvData.size()) != uvData.size()) {
            setError(error, errorCapacity, "Could not decode TEXCOORD_0 accessor data");
            return false;
        }
    }
    cgltf_float world[16];
    if (node) cgltf_node_transform_world(node, world);
    else {
        std::memset(world, 0, sizeof(world));
        world[0]=world[5]=world[10]=world[15]=1.0f;
    }
    const unsigned int baseVertex = static_cast<unsigned int>(output->vertices.size());
    for (cgltf_size i = 0; i < positions->count; ++i) {
        GltfStaticVertex vertex = {};
        transformPosition(world, &positionData[i * 3], vertex.position);
        if (normals) transformNormal(world, &normalData[i * 3], vertex.normal);
        else { vertex.normal[0]=0.0f; vertex.normal[1]=1.0f; vertex.normal[2]=0.0f; }
        if (texcoords) {
            vertex.uv[0]=uvData[i * 2];
            vertex.uv[1]=uvData[i * 2 + 1];
        }
        output->vertices.push_back(vertex);
    }
    GltfPrimitiveRange range;
    range.firstIndex = output->indices.size();
    range.materialIndex = primitive.material
        ? cgltf_material_index(data, primitive.material)
        : static_cast<std::size_t>(-1);
    if (primitive.indices) {
        const cgltf_size count = primitive.indices->count;
        std::vector<cgltf_uint> unpacked(count);
        if (cgltf_accessor_unpack_indices(primitive.indices, unpacked.data(),
                                          sizeof(cgltf_uint), count) != count) {
            setError(error, errorCapacity, "Could not decode primitive indices");
            return false;
        }
        for (cgltf_size i = 0; i < count; ++i) {
            if (unpacked[i] >= positions->count) {
                setError(error, errorCapacity, "Primitive index is outside POSITION accessor");
                return false;
            }
            output->indices.push_back(baseVertex + unpacked[i]);
        }
    } else {
        for (cgltf_size i = 0; i < positions->count; ++i)
            output->indices.push_back(baseVertex + static_cast<unsigned int>(i));
    }
    range.indexCount = output->indices.size() - range.firstIndex;
    if (range.indexCount % 3 != 0) {
        setError(error, errorCapacity, "Triangle-list index count is not divisible by three");
        return false;
    }
    output->primitives.push_back(range);
    return true;
}


bool loadGlbNodeMeshes(const void* bytes, std::size_t byteCount,
                       std::vector<GltfNodeMeshData>* nodeMeshes,
                       char* error, std::size_t errorCapacity) {
    if (nodeMeshes) nodeMeshes->clear();
    setError(error, errorCapacity, "");
    if (!nodeMeshes) {
        setError(error, errorCapacity, "Node mesh output is required");
        return false;
    }
    cgltf_data* data = parseValidatedGlb(bytes, byteCount, error, errorCapacity);
    if (!data) return false;
    for (cgltf_size i = 0; i < data->buffers_count; ++i) {
        if (!data->buffers[i].data && data->buffers[i].size > 0) {
            setError(error, errorCapacity, "GLB buffer data is unavailable or external");
            cgltf_free(data);
            return false;
        }
    }
    for (cgltf_size n = 0; n < data->nodes_count; ++n) {
        const cgltf_node* node = &data->nodes[n];
        if (!node->mesh) continue;
        GltfNodeMeshData entry;
        entry.nodeIndex = static_cast<std::size_t>(n);
        for (cgltf_size p = 0; p < node->mesh->primitives_count; ++p) {
            if (!appendPrimitive(data, nullptr, node->mesh->primitives[p],
                                 &entry.mesh, error, errorCapacity)) {
                cgltf_free(data);
                nodeMeshes->clear();
                return false;
            }
        }
        if (!entry.mesh.vertices.empty() && !entry.mesh.indices.empty())
            nodeMeshes->push_back(entry);
    }
    cgltf_free(data);
    if (nodeMeshes->empty()) {
        setError(error, errorCapacity, "GLB contains no node-attached triangle meshes");
        return false;
    }
    return true;
}

bool loadGlbStaticMesh(const void* bytes, std::size_t byteCount,
                       GltfStaticMeshData* mesh, char* error,
                       std::size_t errorCapacity) {
    if (mesh) mesh->clear();
    setError(error, errorCapacity, "");
    if (!mesh) {
        setError(error, errorCapacity, "Mesh output is required");
        return false;
    }
    cgltf_data* data = parseValidatedGlb(bytes, byteCount, error, errorCapacity);
    if (!data) return false;
    for (cgltf_size i = 0; i < data->buffers_count; ++i) {
        if (!data->buffers[i].data && data->buffers[i].size > 0) {
            setError(error, errorCapacity, "GLB buffer data is unavailable or external");
            cgltf_free(data);
            mesh->clear();
            return false;
        }
    }
    for (cgltf_size n = 0; n < data->nodes_count; ++n) {
        const cgltf_node* node = &data->nodes[n];
        if (!node->mesh) continue;
        for (cgltf_size p = 0; p < node->mesh->primitives_count; ++p) {
            if (!appendPrimitive(data, node, node->mesh->primitives[p],
                                 mesh, error, errorCapacity)) {
                cgltf_free(data);
                mesh->clear();
                return false;
            }
        }
    }
    cgltf_free(data);
    if (mesh->vertices.empty() || mesh->indices.empty()) {
        setError(error, errorCapacity, "GLB contains no supported triangle mesh");
        mesh->clear();
        return false;
    }
    return true;
}
