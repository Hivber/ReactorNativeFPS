#pragma once

struct cgltf_data;
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct VRMMtoonMaterialInfo {
    uint32_t materialIndex = 0;
    float shadingToonyFactor = 0.9f;
    float shadingShiftFactor = 0.0f;
    float giEqualizationFactor = 0.9f;
    float rimLightingMixFactor = 1.0f;
    float outlineWidthFactor = 0.0f;
};

struct VRMInfo {
    bool valid = false;
    int version = 0;
    std::string specVersion;
    std::string title;
    std::string author;
    size_t humanoidBoneCount = 0;
    size_t springChainCount = 0;
    size_t springJointCount = 0;
    size_t expressionCount = 0;
    size_t mtoonMaterialCount = 0;
    size_t nodeConstraintCount = 0;
    bool hasVrmAnimation = false;
    std::vector<VRMMtoonMaterialInfo> mtoonMaterials;
};

// Reads VRM extension JSON already parsed by cgltf. It does not own or free data.
bool vrmInspectExtensions(const cgltf_data* data, VRMInfo* outInfo);

// Small schema smoke-test for both VRM versions and the main runtime extensions.
bool vrmParserSelfTest();
