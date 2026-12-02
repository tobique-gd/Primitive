#version 450
#extension GL_EXT_mesh_shader : require
#extension GL_EXT_shader_8bit_storage : require
#extension GL_EXT_shader_explicit_arithmetic_types_int8 : require
#extension GL_KHR_shader_subgroup_ballot : require

layout(local_size_x = 32, local_size_y = 1, local_size_z = 1) in;

struct MeshletBound {
    float center[3];
    float radius;

    float cone_apex[3];
    float cone_axis[3];
    float cone_cutoff;

    int8_t cone_axis_s8[3];
    int8_t cone_cutoff_s8;
};

layout(std140, binding = 1) uniform TransformationData {
    mat4 modelMatrix;
    mat4 viewProjectionMatrix;
    vec4 cameraPosition;
};

layout(std430, binding = 5) readonly buffer MeshletBoundsBuffer {
    MeshletBound meshlet_bounds[];
};

layout(push_constant) uniform PushConstants {
    uint meshlet_count;
};

struct TaskPayload {
    uint meshlet_indices[32];
};

taskPayloadSharedEXT TaskPayload payload;

void main() {
    uint gid = gl_GlobalInvocationID.x;
    bool visible = false;

    if (gid < meshlet_count) {
        MeshletBound bound = meshlet_bounds[gid];

        vec3 camera_position_obj = (inverse(modelMatrix) * vec4(cameraPosition.xyz, 1.0)).xyz;
        vec3 cone_apex = vec3(bound.cone_apex[0], bound.cone_apex[1], bound.cone_apex[2]);
        vec3 cone_axis = vec3(bound.cone_axis[0], bound.cone_axis[1], bound.cone_axis[2]);

        visible = dot(normalize(cone_apex - camera_position_obj), cone_axis) < bound.cone_cutoff;
    }
    visible = gid < meshlet_count;

    uvec4 ballot = subgroupBallot(visible);
    uint visible_count = subgroupBallotBitCount(ballot);
    uint local_offset = subgroupBallotExclusiveBitCount(ballot);

    if (visible) {
        payload.meshlet_indices[local_offset] = gid;
    }

    if (gl_LocalInvocationID.x == 0) {
        EmitMeshTasksEXT(visible_count, 1, 1);
    }
}
