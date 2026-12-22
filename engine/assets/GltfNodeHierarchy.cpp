#include "GltfNodeHierarchy.hpp"

#include "../../third_party/cgltf/cgltf.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
const std::size_t kMaxNodes = 4096;
const std::size_t kMaxChildEdges = 16384;
const std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

void setError(char* output, std::size_t capacity, const char* message) {
    if (output && capacity) std::snprintf(output, capacity, "%s", message ? message : "Unknown node hierarchy error");
}

struct JsonCursor {
    const char* data;
    std::size_t size;
    std::size_t pos;
};

void skipWhitespace(JsonCursor* c) {
    while (c->pos < c->size && (c->data[c->pos] == ' ' || c->data[c->pos] == '\n' ||
           c->data[c->pos] == '\r' || c->data[c->pos] == '\t')) ++c->pos;
}

bool parseString(JsonCursor* c, const char** start, std::size_t* length) {
    skipWhitespace(c);
    if (c->pos >= c->size || c->data[c->pos] != '"') return false;
    const std::size_t begin = ++c->pos;
    while (c->pos < c->size) {
        const char ch = c->data[c->pos++];
        if (ch == '"') {
            if (start) *start = c->data + begin;
            if (length) *length = c->pos - begin - 1;
            return true;
        }
        if (ch == '\\') {
            if (c->pos >= c->size) return false;
            const char escaped = c->data[c->pos++];
            if (escaped == 'u') {
                if (c->size - c->pos < 4) return false;
                for (int i = 0; i < 4; ++i) {
                    const char h = c->data[c->pos++];
                    if (!((h >= '0' && h <= '9') || (h >= 'a' && h <= 'f') || (h >= 'A' && h <= 'F'))) return false;
                }
            } else if (escaped != '"' && escaped != '\\' && escaped != '/' &&
                       escaped != 'b' && escaped != 'f' && escaped != 'n' &&
                       escaped != 'r' && escaped != 't') return false;
        } else if (static_cast<unsigned char>(ch) < 0x20) return false;
    }
    return false;
}

bool skipValue(JsonCursor* c);

bool skipArray(JsonCursor* c) {
    ++c->pos;
    skipWhitespace(c);
    if (c->pos < c->size && c->data[c->pos] == ']') { ++c->pos; return true; }
    for (;;) {
        if (!skipValue(c)) return false;
        skipWhitespace(c);
        if (c->pos >= c->size) return false;
        if (c->data[c->pos] == ']') { ++c->pos; return true; }
        if (c->data[c->pos++] != ',') return false;
    }
}

bool skipObject(JsonCursor* c) {
    ++c->pos;
    skipWhitespace(c);
    if (c->pos < c->size && c->data[c->pos] == '}') { ++c->pos; return true; }
    for (;;) {
        if (!parseString(c, nullptr, nullptr)) return false;
        skipWhitespace(c);
        if (c->pos >= c->size || c->data[c->pos++] != ':') return false;
        if (!skipValue(c)) return false;
        skipWhitespace(c);
        if (c->pos >= c->size) return false;
        if (c->data[c->pos] == '}') { ++c->pos; return true; }
        if (c->data[c->pos++] != ',') return false;
    }
}

bool skipValue(JsonCursor* c) {
    skipWhitespace(c);
    if (c->pos >= c->size) return false;
    const char ch = c->data[c->pos];
    if (ch == '"') return parseString(c, nullptr, nullptr);
    if (ch == '{') return skipObject(c);
    if (ch == '[') return skipArray(c);
    const std::size_t begin = c->pos;
    while (c->pos < c->size && c->data[c->pos] != ',' && c->data[c->pos] != '}' &&
           c->data[c->pos] != ']' && c->data[c->pos] != ' ' && c->data[c->pos] != '\n' &&
           c->data[c->pos] != '\r' && c->data[c->pos] != '\t') ++c->pos;
    return c->pos > begin;
}

bool isKey(const char* key, std::size_t length, const char* expected) {
    return std::strlen(expected) == length && std::memcmp(key, expected, length) == 0;
}

bool parseMeshIndex(JsonCursor* c, std::size_t meshCount, std::size_t* meshIndex) {
    skipWhitespace(c);
    const std::size_t begin = c->pos;
    if (begin >= c->size || c->data[begin] < '0' || c->data[begin] > '9') return false;
    std::size_t value = 0;
    while (c->pos < c->size && c->data[c->pos] >= '0' && c->data[c->pos] <= '9') {
        const unsigned digit = static_cast<unsigned>(c->data[c->pos++] - '0');
        if (value > (std::numeric_limits<std::size_t>::max() - digit) / 10) return false;
        value = value * 10 + digit;
    }
    if (c->pos < c->size) {
        const char next = c->data[c->pos];
        if (next == '.' || next == 'e' || next == 'E' || next == '+' || next == '-') return false;
    }
    if (value >= meshCount) return false;
    *meshIndex = value;
    return true;
}

bool validateNodeObject(JsonCursor* c, std::size_t meshCount, bool* hasMesh, std::size_t* meshIndex) {
    skipWhitespace(c);
    if (c->pos >= c->size || c->data[c->pos++] != '{') return false;
    *hasMesh = false;
    skipWhitespace(c);
    if (c->pos < c->size && c->data[c->pos] == '}') { ++c->pos; return true; }
    for (;;) {
        const char* key = nullptr;
        std::size_t keyLength = 0;
        if (!parseString(c, &key, &keyLength)) return false;
        skipWhitespace(c);
        if (c->pos >= c->size || c->data[c->pos++] != ':') return false;
        if (isKey(key, keyLength, "mesh")) {
            if (*hasMesh || !parseMeshIndex(c, meshCount, meshIndex)) return false;
            *hasMesh = true;
        } else if (!skipValue(c)) return false;
        skipWhitespace(c);
        if (c->pos >= c->size) return false;
        if (c->data[c->pos] == '}') { ++c->pos; return true; }
        if (c->data[c->pos++] != ',') return false;
    }
}

bool validateEncodedNodeMeshIndices(const char* json, std::size_t jsonSize,
                                    std::size_t nodeCount, std::size_t meshCount,
                                    const cgltf_data* data) {
    if (!json || !data) return false;
    JsonCursor c = {json, jsonSize, 0};
    skipWhitespace(&c);
    if (c.pos >= c.size || c.data[c.pos++] != '{') return false;
    bool foundNodes = false;
    skipWhitespace(&c);
    while (c.pos < c.size && c.data[c.pos] != '}') {
        const char* key = nullptr;
        std::size_t keyLength = 0;
        if (!parseString(&c, &key, &keyLength)) return false;
        skipWhitespace(&c);
        if (c.pos >= c.size || c.data[c.pos++] != ':') return false;
        if (isKey(key, keyLength, "nodes")) {
            if (foundNodes) return false;
            foundNodes = true;
            skipWhitespace(&c);
            if (c.pos >= c.size || c.data[c.pos++] != '[') return false;
            std::size_t index = 0;
            skipWhitespace(&c);
            if (c.pos < c.size && c.data[c.pos] != ']') {
                for (;;) {
                    bool hasMesh = false;
                    std::size_t meshIndex = kInvalidIndex;
                    if (!validateNodeObject(&c, meshCount, &hasMesh, &meshIndex)) return false;
                    if (index >= nodeCount) return false;
                    const cgltf_node& node = data->nodes[index];
                    if (hasMesh) {
                        if (!node.mesh || cgltf_mesh_index(data, node.mesh) != meshIndex) return false;
                    } else if (node.mesh) return false;
                    ++index;
                    skipWhitespace(&c);
                    if (c.pos >= c.size) return false;
                    if (c.data[c.pos] == ']') break;
                    if (c.data[c.pos++] != ',') return false;
                }
            }
            if (c.pos >= c.size || c.data[c.pos++] != ']' || index != nodeCount) return false;
        } else if (!skipValue(&c)) return false;
        skipWhitespace(&c);
        if (c.pos >= c.size) return false;
        if (c.data[c.pos] == '}') break;
        if (c.data[c.pos++] != ',') return false;
        skipWhitespace(&c);
    }
    return (foundNodes || nodeCount == 0) && c.pos < c.size && c.data[c.pos] == '}';
}
}

GltfNodeInfo::GltfNodeInfo()
    : parentIndex(kInvalidIndex), meshIndex(kInvalidIndex), children() {
    std::memset(localTransform, 0, sizeof(localTransform));
    localTransform[0] = localTransform[5] = localTransform[10] = localTransform[15] = 1.0f;
}

void GltfNodeHierarchy::clear() { nodes.clear(); }

bool extractGlbNodeHierarchy(const void* bytes, std::size_t byteCount,
                             GltfNodeHierarchy* hierarchy,
                             char* error, std::size_t errorCapacity) {
    if (hierarchy) hierarchy->clear();
    setError(error, errorCapacity, "");
    if (!hierarchy) {
        setError(error, errorCapacity, "Node hierarchy output is required");
        return false;
    }
    if (!bytes) {
        setError(error, errorCapacity, "GLB input is required");
        return false;
    }

    cgltf_options options = {};
    options.type = cgltf_file_type_glb;
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, byteCount, &data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, "GLB node hierarchy parse failed");
        return false;
    }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success || cgltf_validate(data) != cgltf_result_success) {
        setError(error, errorCapacity, "GLB node hierarchy buffers or structure are invalid");
        cgltf_free(data);
        return false;
    }
    if (data->nodes_count > kMaxNodes) {
        setError(error, errorCapacity, "GLB contains too many nodes");
        cgltf_free(data);
        return false;
    }
    if (!validateEncodedNodeMeshIndices(data->json, data->json_size,
                                        data->nodes_count, data->meshes_count, data)) {
        setError(error, errorCapacity, "GLB contains an invalid encoded node mesh index");
        cgltf_free(data);
        return false;
    }

    GltfNodeHierarchy candidate;
    candidate.nodes.reserve(data->nodes_count);
    std::size_t totalEdges = 0;
    for (cgltf_size i = 0; i < data->nodes_count; ++i) {
        const cgltf_node& source = data->nodes[i];
        if (source.children_count > kMaxChildEdges - totalEdges) {
            setError(error, errorCapacity, "GLB node hierarchy exceeds child-edge limit");
            cgltf_free(data);
            return false;
        }
        totalEdges += source.children_count;

        GltfNodeInfo node;
        node.name = source.name ? source.name : "";
        if (source.parent) {
            node.parentIndex = cgltf_node_index(data, source.parent);
            if (node.parentIndex == kInvalidIndex || node.parentIndex >= data->nodes_count) {
                setError(error, errorCapacity, "GLB node has an invalid parent reference");
                cgltf_free(data);
                return false;
            }
        }
        if (source.mesh) {
            node.meshIndex = cgltf_mesh_index(data, source.mesh);
            if (node.meshIndex == kInvalidIndex || node.meshIndex >= data->meshes_count) {
                setError(error, errorCapacity, "GLB node has an invalid mesh reference");
                cgltf_free(data);
                return false;
            }
        }
        node.children.reserve(source.children_count);
        for (cgltf_size c = 0; c < source.children_count; ++c) {
            const std::size_t childIndex = cgltf_node_index(data, source.children[c]);
            if (childIndex == kInvalidIndex || childIndex >= data->nodes_count) {
                setError(error, errorCapacity, "GLB node has an invalid child reference");
                cgltf_free(data);
                return false;
            }
            node.children.push_back(childIndex);
        }

        cgltf_float local[16];
        cgltf_node_transform_local(&source, local);
        for (std::size_t m = 0; m < 16; ++m) {
            if (!std::isfinite(local[m])) {
                setError(error, errorCapacity, "GLB node contains a non-finite local transform");
                cgltf_free(data);
                return false;
            }
            node.localTransform[m] = local[m];
        }
        candidate.nodes.push_back(node);
    }

    *hierarchy = candidate;
    cgltf_free(data);
    return true;
}
