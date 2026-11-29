
#version 460

layout(location = 0) out vec4 outFragColor;

// Set to 1 to visualize ray/bounding-sphere intersection.
const int DEBUG_MODE = 0;

const int MARCH_STEPS = 96;
const float BOUND_RADIUS_IN_SCALES = 6.0;
const float EPSILON = 1e-6;

const float MAX_2P_DENSITY = 0.54134113;

const float DENSITY_CUTOFF = 0.008;
const float DENSITY_SOFTNESS = 0.055;
const float DENSITY_POWER = 1.15;


// ============================================================
// PUSH CONSTANTS
// ============================================================

layout(push_constant) uniform RaymarchData {
    mat4 inverseViewProjection;
    vec4 cameraPosition;

    // x = screen width
    // y = screen height
    // z = orbital radial scale
    // w = density strength
    vec4 params;
} pc;


// ============================================================
// RAY / SPHERE INTERSECTION
// ============================================================

bool intersectSphere(
    vec3 rayOrigin,
    vec3 rayDirection,
    float radius,
    out float tEnter,
    out float tExit
) {
    float b = dot(rayOrigin, rayDirection);
    float c = dot(rayOrigin, rayOrigin) - radius * radius;

    float discriminant = b * b - c;

    if (discriminant < 0.0) {
        tEnter = 0.0;
        tExit = 0.0;
        return false;
    }

    float root = sqrt(discriminant);

    float nearT = -b - root;
    float farT = -b + root;

    tEnter = max(nearT, 0.0);
    tExit = farT;

    return tExit > tEnter;
}


// ============================================================
// 2P PROBABILITY DENSITY
// ============================================================

float orbitalDensity(
    vec3 position,
    float radialScale
) {
    float r = length(position);

    if (r < EPSILON) {
        return 0.0;
    }

    float x = r / radialScale;
    float cosTheta = position.y / r;

    float radialDensity = x * x * exp(-x);
    float angularDensity = cosTheta * cosTheta;

    return radialDensity * angularDensity;
}


// ============================================================
// DENSITY GRADIENT
// ============================================================

vec3 orbitalDensityGradient(
    vec3 position,
    float radialScale
) {
    float r = length(position);

    if (r < 0.00001) {
        return vec3(0.0);
    }

    float y = position.y;
    float exponential = exp(-r / radialScale);
    float scaleSquared = radialScale * radialScale;

    return (exponential / scaleSquared) * vec3(
        -(position.x * y * y) / (radialScale * r),

        2.0 * y -
        (y * y * y) / (radialScale * r),

        -(position.z * y * y) / (radialScale * r)
    );
}


// ============================================================
// DENSITY TO COLOUR
// ============================================================

vec3 getCloudColor(float normalizedDensity) {
    float d = clamp(normalizedDensity, 0.0, 1.0);

    vec3 outerColor = vec3(
        0.003, 0.012, 0.045
    );

    vec3 middleColor = vec3(
        0.008, 0.075, 0.28
    );

    vec3 brightColor = vec3(
        0.025, 0.28, 0.75
    );

    vec3 coreColor = vec3(
        0.12, 0.55, 1.0
    );

    vec3 color = mix(
        outerColor,
        middleColor,
        smoothstep(0.0, 0.25, d)
    );

    color = mix(
        color,
        brightColor,
        smoothstep(0.25, 0.65, d)
    );

    color = mix(
        color,
        coreColor,
        smoothstep(0.65, 1.0, d)
    );

    return color;
}


// ============================================================
// VOLUMETRIC LIGHTING
// ============================================================

vec3 shadeCloudSample(
    vec3 position,
    float radialScale,
    float normalizedDensity,
    vec3 rayDirection
) {
    vec3 gradient = orbitalDensityGradient(
        position,
        radialScale
    );

    float gradientLength = length(gradient);

    vec3 normal;

    if (gradientLength > 0.000001) {
        normal = gradient / gradientLength;
    }
    else {
        normal = vec3(
            0.0,
            position.y >= 0.0 ? 1.0 : -1.0,
            0.0
        );
    }

    vec3 lightDirection = normalize(
        vec3(-0.45, 0.75, 0.5)
    );

    float diffuse = abs(
        dot(normal, lightDirection)
    );

    float lighting = 0.3 + 0.7 * diffuse;

    vec3 viewDirection = -rayDirection;

    float viewAlignment = abs(
        dot(normal, viewDirection)
    );

    float rim = pow(
        1.0 - clamp(viewAlignment, 0.0, 1.0),
        3.0
    );

    vec3 color = getCloudColor(normalizedDensity);

    color *= lighting;

    color += vec3(
        0.025, 0.16, 0.4
    ) * rim * 0.45;

    return color;
}


// ============================================================
// RAY MARCHING
// ============================================================

vec4 rayMarch(
    vec3 rayOrigin,
    vec3 rayDirection
) {
    float radialScale = max(pc.params.z, 0.0001);
    float densityStrength = max(pc.params.w, 0.0);

    float boundRadius =
        radialScale * BOUND_RADIUS_IN_SCALES;

    float tEnter;
    float tExit;

    if (!intersectSphere(
        rayOrigin,
        rayDirection,
        boundRadius,
        tEnter,
        tExit
    )) {
        return vec4(0.0);
    }

    float stepLength =
        (tExit - tEnter) / float(MARCH_STEPS);

    vec3 accumulatedColor = vec3(0.0);
    float accumulatedAlpha = 0.0;

    for (int i = 0; i < MARCH_STEPS; ++i) {

        float t = tEnter +
            (float(i) + 0.5) * stepLength;

        vec3 samplePosition =
            rayOrigin + rayDirection * t;

        float density = orbitalDensity(
            samplePosition,
            radialScale
        );

        float normalizedDensity = clamp(
            density / MAX_2P_DENSITY,
            0.0,
            1.0
        );

        float densityFade = smoothstep(
            DENSITY_CUTOFF,
            DENSITY_CUTOFF + DENSITY_SOFTNESS,
            normalizedDensity
        );

        float shapedDensity =
            pow(normalizedDensity, DENSITY_POWER)
            * densityFade;

        float effectiveDensity =
            MAX_2P_DENSITY * shapedDensity;

        if (effectiveDensity > 0.00001) {

            float opticalDepth =
                effectiveDensity *
                densityStrength *
                (stepLength / radialScale);

            float sampleAlpha =
                1.0 - exp(-opticalDepth);

            float transmittance =
                1.0 - accumulatedAlpha;

            vec3 sampleColor = shadeCloudSample(
                samplePosition,
                radialScale,
                normalizedDensity,
                rayDirection
            );

            accumulatedColor +=
                transmittance *
                sampleAlpha *
                sampleColor;

            accumulatedAlpha +=
                transmittance * sampleAlpha;
        }

        // Early termination.
        if (accumulatedAlpha > 0.995) {
            break;
        }
    }

    return vec4(
        accumulatedColor,
        accumulatedAlpha
    );
}


// ============================================================
// MAIN
// ============================================================

void main() {

    vec2 screenSize = max(
        pc.params.xy,
        vec2(1.0)
    );

    vec2 uv = gl_FragCoord.xy / screenSize;

    vec2 ndc = uv * 2.0 - 1.0;


    // Reconstruct near and far points in world space.
    vec4 nearH = pc.inverseViewProjection *
        vec4(ndc, 0.0, 1.0);

    vec4 farH = pc.inverseViewProjection *
        vec4(ndc, 1.0, 1.0);

    if (
        abs(nearH.w) < EPSILON ||
        abs(farH.w) < EPSILON
    ) {
        outFragColor = vec4(
            0.0015,
            0.003,
            0.009,
            1.0
        );

        return;
    }

    vec3 nearWorld = nearH.xyz / nearH.w;
    vec3 farWorld = farH.xyz / farH.w;

    vec3 rayOrigin = pc.cameraPosition.xyz;

    vec3 rayDirection = normalize(
        farWorld - nearWorld
    );


    // Debug mode.
    float radialScale = max(
        pc.params.z,
        0.0001
    );

    float boundRadius =
        radialScale * BOUND_RADIUS_IN_SCALES;

    if (DEBUG_MODE == 1) {

        float tEnter;
        float tExit;

        bool hit = intersectSphere(
            rayOrigin,
            rayDirection,
            boundRadius,
            tEnter,
            tExit
        );

        outFragColor = hit
            ? vec4(0.0, 1.0, 0.0, 1.0)
            : vec4(0.0, 0.0, 0.0, 1.0);

        return;
    }


    // Ray march the orbital.
    vec4 cloud = rayMarch(
        rayOrigin,
        rayDirection
    );


    // Background.
    vec3 background = vec3(
        0.0015,
        0.003,
        0.009
    );

    vec3 finalColor = background + cloud.rgb;

    outFragColor = vec4(
        finalColor,
        1.0
    );
}
