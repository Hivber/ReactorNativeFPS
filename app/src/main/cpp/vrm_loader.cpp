#define USE_VRMC_VRM_0_0
#define USE_VRMC_VRM_1_0
#include <nlohmann/json.hpp>
#include <VRMC/VRM.h>
#include "vrm_loader.h"
#include "cgltf.h"

#include <android/log.h>
#include <cstring>
#include <exception>
#include <string>

#define VRMLOG(...) __android_log_print(ANDROID_LOG_INFO, "ReactorFPS-VRM", __VA_ARGS__)

using nlohmann::json;

static const cgltf_extension* findExtension(const cgltf_extension* extensions,
                                             cgltf_size count,
                                             const char* name) {
    if (!extensions || !name) return nullptr;
    for (cgltf_size i = 0; i < count; ++i) {
        if (extensions[i].name && std::strcmp(extensions[i].name, name) == 0) {
            return &extensions[i];
        }
    }
    return nullptr;
}

static size_t objectSize(const json& value) {
    return value.is_object() || value.is_array() ? value.size() : 0;
}

static void parseMtoonMaterials(const cgltf_data* data, VRMInfo& info) {
    if (!data || !data->materials) return;
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const cgltf_material& material = data->materials[i];
        const cgltf_extension* extension =
                findExtension(material.extensions, material.extensions_count,
                              "VRMC_materials_mtoon");
        if (!extension || !extension->data) continue;
        try {
            const json source = json::parse(extension->data);
            VRMC_VRM_1_0::MaterialsMtoon mtoon{};
            VRMC_VRM_1_0::from_json(source, mtoon);
            VRMMtoonMaterialInfo item{};
            item.materialIndex = static_cast<uint32_t>(i);
            item.shadingToonyFactor = mtoon.shadingToonyFactor;
            item.shadingShiftFactor = mtoon.shadingShiftFactor;
            item.giEqualizationFactor = mtoon.giEqualizationFactor;
            item.rimLightingMixFactor = mtoon.rimLightingMixFactor;
            item.outlineWidthFactor = mtoon.outlineWidthFactor;
            info.mtoonMaterials.push_back(item);
        } catch (const std::exception& error) {
            VRMLOG("MToon material %u parse failed: %s",
                   static_cast<unsigned>(i), error.what());
        }
    }
    info.mtoonMaterialCount = info.mtoonMaterials.size();
}

bool vrmInspectExtensions(const cgltf_data* data, VRMInfo* outInfo) {
    if (!data || !outInfo) return false;
    *outInfo = VRMInfo{};

    const cgltf_extension* vrm0 =
            findExtension(data->data_extensions, data->data_extensions_count, "VRM");
    const cgltf_extension* vrm1 =
            findExtension(data->data_extensions, data->data_extensions_count, "VRMC_vrm");

    try {
        if (vrm1 && vrm1->data) {
            const json source = json::parse(vrm1->data);
            VRMC_VRM_1_0::Vrm vrm{};
            VRMC_VRM_1_0::from_json(source, vrm);
            outInfo->valid = true;
            outInfo->version = 1;
            outInfo->specVersion = vrm.specVersion;
            outInfo->title = vrm.meta.name;
            if (!vrm.meta.authors.empty()) {
                for (size_t i = 0; i < vrm.meta.authors.size(); ++i) {
                    if (i) outInfo->author += ", ";
                    outInfo->author += vrm.meta.authors[i];
                }
            }
            if (source.contains("humanoid") &&
                source["humanoid"].is_object() &&
                source["humanoid"].contains("humanBones")) {
                outInfo->humanoidBoneCount =
                        objectSize(source["humanoid"]["humanBones"]);
            }
            if (source.contains("expressions") && source["expressions"].is_object()) {
                const json& expressions = source["expressions"];
                if (expressions.contains("preset"))
                    outInfo->expressionCount += objectSize(expressions["preset"]);
                if (expressions.contains("custom"))
                    outInfo->expressionCount += objectSize(expressions["custom"]);
            }
        } else if (vrm0 && vrm0->data) {
            const json source = json::parse(vrm0->data);
            VRMC_VRM_0_0::Vrm vrm{};
            VRMC_VRM_0_0::from_json(source, vrm);
            outInfo->valid = true;
            outInfo->version = 0;
            outInfo->specVersion = vrm.specVersion;
            outInfo->title = vrm.meta.title;
            outInfo->author = vrm.meta.author;
            outInfo->humanoidBoneCount = vrm.humanoid.humanBones.size();
            outInfo->springChainCount = vrm.secondaryAnimation.boneGroups.size();
            for (const auto& spring : vrm.secondaryAnimation.boneGroups)
                outInfo->springJointCount += spring.bones.size();
            outInfo->expressionCount =
                    vrm.blendShapeMaster.blendShapeGroups.size();
            for (const auto& material : vrm.materialProperties) {
                if (material.shader.find("MToon") != std::string::npos)
                    ++outInfo->mtoonMaterialCount;
            }
        } else {
            return false;
        }

        const cgltf_extension* springExtension =
                findExtension(data->data_extensions, data->data_extensions_count,
                              "VRMC_springBone");
        if (springExtension && springExtension->data && outInfo->version == 1) {
            const json source = json::parse(springExtension->data);
            VRMC_VRM_1_0::SpringBone springBone{};
            VRMC_VRM_1_0::from_json(source, springBone);
            outInfo->springChainCount = springBone.springs.size();
            for (const auto& spring : springBone.springs)
                outInfo->springJointCount += spring.joints.size();
        }

        const cgltf_extension* animationExtension =
                findExtension(data->data_extensions, data->data_extensions_count,
                              "VRMC_vrm_animation");
        if (animationExtension && animationExtension->data) {
            const json source = json::parse(animationExtension->data);
            VRMC_VRM_1_0::VrmAnimation animation{};
            VRMC_VRM_1_0::from_json(source, animation);
            outInfo->hasVrmAnimation = true;
        }

        if (data->nodes) {
            for (cgltf_size i = 0; i < data->nodes_count; ++i) {
                const cgltf_node& node = data->nodes[i];
                const cgltf_extension* constraint =
                        findExtension(node.extensions, node.extensions_count,
                                      "VRMC_node_constraint");
                if (constraint && constraint->data) {
                    const json source = json::parse(constraint->data);
                    VRMC_VRM_1_0::NodeConstraintextension parsed{};
                    VRMC_VRM_1_0::from_json(source, parsed);
                    ++outInfo->nodeConstraintCount;
                }
            }
        }

        if (outInfo->version == 1) parseMtoonMaterials(data, *outInfo);
        VRMLOG("Detected VRM %d spec=%s title=%s humanoid=%zu springs=%zu/%zu expressions=%zu MToon=%zu VRMA=%d constraints=%zu",
               outInfo->version, outInfo->specVersion.c_str(),
               outInfo->title.c_str(), outInfo->humanoidBoneCount,
               outInfo->springChainCount, outInfo->springJointCount,
               outInfo->expressionCount, outInfo->mtoonMaterialCount,
               outInfo->hasVrmAnimation ? 1 : 0,
               outInfo->nodeConstraintCount);
        return true;
    } catch (const std::exception& error) {
        VRMLOG("VRM extension parse failed: %s", error.what());
        *outInfo = VRMInfo{};
        return false;
    }
}

bool vrmParserSelfTest() {
    try {
        const json vrm0Source = json::parse(R"({"specVersion":"0.0"})");
        VRMC_VRM_0_0::Vrm vrm0{};
        VRMC_VRM_0_0::from_json(vrm0Source, vrm0);
        if (vrm0.specVersion != "0.0") return false;

        const json vrm1Source = json::parse(R"({"specVersion":"1.0"})");
        VRMC_VRM_1_0::Vrm vrm1{};
        VRMC_VRM_1_0::from_json(vrm1Source, vrm1);
        if (vrm1.specVersion != "1.0") return false;

        VRMC_VRM_1_0::SpringBone spring{};
        VRMC_VRM_1_0::from_json(
                json::parse(R"({"specVersion":"1.0","springs":[{"joints":[{"node":2}]}]})"),
                spring);
        if (spring.springs.size() != 1 || spring.springs[0].joints.size() != 1)
            return false;

        VRMC_VRM_1_0::MaterialsMtoon mtoon{};
        VRMC_VRM_1_0::from_json(
                json::parse(R"({"specVersion":"1.0","shadingToonyFactor":0.75})"),
                mtoon);
        if (mtoon.specVersion != "1.0" || mtoon.shadingToonyFactor != 0.75f)
            return false;

        VRMC_VRM_1_0::VrmAnimation animation{};
        VRMC_VRM_1_0::from_json(
                json::parse(R"({"specVersion":"1.0","humanoid":{"humanBones":{"hips":{"node":1}}}})"),
                animation);
        return animation.specVersion == "1.0" &&
               animation.humanoid.humanBones.hips.node == 1;
    } catch (const std::exception& error) {
        VRMLOG("VRM parser self-test failed: %s", error.what());
        return false;
    }
}
