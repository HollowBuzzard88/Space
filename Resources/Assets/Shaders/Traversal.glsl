#type compute
#version 460 core
// Work through 64 pixels at a time instead of just one
layout (local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout (rgba32f, binding = 0) uniform writeonly image2D screenImg;

const vec3 SOLID_COL = vec3(0.23, 0.46, 0.84);

//TODO: Make voxel Data actually inhabit some data (e.g. material ID used by the fragment shader -> set texture pixel to some data the fragment shader can use)
struct OctreeNode
{
    uint firstChildIndex;   // 0 = leaf
    uint voxelData;         // 0 = empty/air, >0 = color unpacked
};

layout(std430, binding = 1) readonly buffer OctreeBuffer { OctreeNode nodes[]; };

uniform float worldSize;

uniform vec3 cameraPos;

uniform mat4 invProjection; // glm::inverse(projectionMatrix)
uniform mat4 invView;       // glm::inverse(viewMatrix)
uniform mat4 invModel;

vec2 intersectAABB(vec3 origin, vec3 dir, vec3 boxMin, vec3 boxMax)
{
    // Clamp direction to a minimum of 0.00000001
    vec3 safeDir = vec3(
        abs(dir.x) < 1e-8 ? 1e-8 : dir.x,
        abs(dir.y) < 1e-8 ? 1e-8 : dir.y,
        abs(dir.z) < 1e-8 ? 1e-8 : dir.z
    );
    vec3 invDir = 1.0 / safeDir;

    // Result of setting each plane equal to the ray
    vec3 t0 = (boxMin - origin) * invDir;
    vec3 t1 = (boxMax - origin) * invDir;

    // This gives us the positions at which the ray intersects with the planes of the cube (but stretching to infinity)

    // if t0 is greater than t1 the ray is traveling on the negative axis due it's direction, so we swap the vectors
    vec3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);

    // Now we calculate t of the nearest and farthest intersection
    float tNear = max(max(tMin.x, tMin.y), tMin.z);
    float tFar  = min(min(tMax.x, tMax.y), tMax.z);

    return vec2(tNear, tFar);
}

vec3 getRayDirection(ivec2 pixel, ivec2 screenSize)
{
    // Normalize the position to [0, 1] ( 'pixel + 0.5' because the the ray shoots through center of pixel )
    vec2 uv = (vec2(pixel) + 0.5) / vec2(screenSize);
    // Remap to [-1, 1] (Normalized Device Coordinates)
    vec2 ndc = (uv * 2.0) - 1.0;

    // Unproject from clip space to camera/view space (z = -1 points forward in OpenGL)
    vec4 viewRay = invProjection * vec4(ndc.x, ndc.y, -1.0, 1.0);
    viewRay = vec4(viewRay.xy, -1.0, 0.0);  // w = 0 because it's a direction not position

    // Rotate from view space into world space
    vec3 rayDir = (invView * viewRay).xyz;
    return normalize(rayDir);
}

/* The following algorithm is used here:
    1. Perform safety check(check if we even need to do any raymarching)
    2. Go to root node
    3. Descend into the child of current node you intersect and check for leaf node
    4. if you find filled leaf -> Draw pixel(end). if you find empty leaf -> Go on layer higher
    5. find next child on the current layer
    6. Go to 3. and continue unitl:
        a) 4. exits
        b) ray exits the root nodes bounding box
*/
bool traversal(vec3 origin, vec3 dir, out vec3 color)
{
    // Default color to a bg color
    color = vec3(0.05, 0.05, 0.08);

    // Nr. 1 -> Safety check
    // Check wether the root has no children => is completely empty/filled
    if (nodes[0].firstChildIndex == 0)
    {
        if (nodes[0].voxelData > 0) // Root is fully solid
        {
            color = unpackUnorm4x8(nodes[0].voxelData).rgb;
            return true;
        }
        return false;
    }

    // Nr. 2 -> Go to root node
    vec2 intersect = intersectAABB(origin, dir, vec3(0.0), vec3(worldSize));

    // Ray misses the root                              Box behind ray (inverse of direction)
    if (intersect.x /*tNear*/ > intersect.y /*tFar*/ || intersect.y /*tFar*/ < 0.0) return false;

    vec3 entryPoint = (intersect.x <= 0.0) ?
        origin : // Ray starts inside of root node
        origin + (dir * (intersect.x + 0.0001)); // Add a small buffer so that floating piont inaccuracy doesn't screw us
        // Multiply by the distance the ray must travel to first enter the root node

    // Technically redundant but makes code more readable
    vec3 rayPos = entryPoint;

    // The ray will travel a maximum of 256 times
    for (int i = 0; i < 256; i++)
    {
        // Nr. 5 -> Check out-of-bounds
        // Exit if any ray has exited the root node of size [0, worldSize]
        if (any(lessThan(rayPos, vec3(0.0))) || any(greaterThan(rayPos, vec3(worldSize)))) return false;

        uint nodeIdx = 0;
        vec3 nodeMin = vec3(0.0);
        float nodeSize = worldSize;

        // Nr. 3 -> Descend into children
        while (nodes[nodeIdx].firstChildIndex != 0)
        {
            float halfSize = nodeSize * 0.5;
            vec3 center = nodeMin + vec3(halfSize);

            uvec3 octantBits = uvec3(greaterThanEqual(rayPos, center));
            uint childOffset = (octantBits.x << 2) | (octantBits.y << 1) | octantBits.z;    // Find the child to descend to in a 1D array

            nodeIdx = nodes[nodeIdx].firstChildIndex + childOffset;
            nodeMin += vec3(octantBits) * halfSize;
            nodeSize = halfSize;
        }

        // Nr. 4 -> Check for filled leaf
        if (nodes[nodeIdx].voxelData > 0)
        {
            // Nr. 4 -> Hit filled leaf -> exit
            color = unpackUnorm4x8(nodes[nodeIdx].voxelData).rgb;
            return true;
        }

        // Nr. 4 -> Didn't hit filled leaf -> Find next node and repeat
        vec2 AABB = intersectAABB(rayPos, dir, nodeMin, nodeMin + vec3(nodeSize));
        float tExit = AABB.y;   // tFar of AABB Intersection
        float epsilon = nodeSize * 1e-3;
        rayPos += dir * (tExit + epsilon);
    }

    // Didn't hit any filled nodes
    return false;
}

void main()
{
    ivec2 imageSize = imageSize(screenImg);
    ivec2 pixelCoord = ivec2(gl_GlobalInvocationID.xy);

    // Break if pixel is outside of rendering area
    if (any(greaterThanEqual(pixelCoord, imageSize))) return;

    vec3 rayOrigin = cameraPos;
    vec3 rayDir = getRayDirection(pixelCoord, imageSize);

    vec3 localOrigin = (invModel * vec4(rayOrigin, 1.0)).xyz;   // w = 1.0
    vec3 localDir = (invModel * vec4(rayDir, 0.0)).xyz;         // w = 0.0

    vec3 outputCol;
    uint steps = 0;
    vec3 color;

    if (traversal(localOrigin, localDir.xyz, color))
    {
        imageStore(screenImg, pixelCoord, vec4(color, 1.0));
        return;
    }

    imageStore(screenImg, pixelCoord, vec4(color, 1.0));
}
