#version 420

// required by GLSL spec Sect 4.5.3 (though nvidia does not, amd does)
precision highp float;

///////////////////////////////////////////////////////////////////////////////
// Material
///////////////////////////////////////////////////////////////////////////////
uniform vec3 material_color;
uniform float material_reflectivity;
uniform float material_metalness;
uniform float material_fresnel;
uniform float material_shininess;
uniform float material_emission;

uniform int has_emission_texture;
uniform int has_color_texture;
layout(binding = 0) uniform sampler2D colorMap;
layout(binding = 5) uniform sampler2D emissiveMap;

///////////////////////////////////////////////////////////////////////////////
// Environment
///////////////////////////////////////////////////////////////////////////////
layout(binding = 6) uniform sampler2D environmentMap;
layout(binding = 7) uniform sampler2D irradianceMap;
layout(binding = 8) uniform sampler2D reflectionMap;
uniform float environment_multiplier;

///////////////////////////////////////////////////////////////////////////////
// Light source
///////////////////////////////////////////////////////////////////////////////
uniform vec3 point_light_color = vec3(1.0, 1.0, 1.0);
uniform float point_light_intensity_multiplier = 50.0;

///////////////////////////////////////////////////////////////////////////////
// Constants
///////////////////////////////////////////////////////////////////////////////
#define PI 3.14159265359

///////////////////////////////////////////////////////////////////////////////
// Input varyings from vertex shader
///////////////////////////////////////////////////////////////////////////////
in vec2 texCoord;
in vec3 viewSpaceNormal;
in vec3 viewSpacePosition;

///////////////////////////////////////////////////////////////////////////////
// Input uniform variables
///////////////////////////////////////////////////////////////////////////////
uniform mat4 viewInverse;
uniform vec3 viewSpaceLightPosition;

///////////////////////////////////////////////////////////////////////////////
// Output color
///////////////////////////////////////////////////////////////////////////////
layout(location = 0) out vec4 fragmentColor;



vec3 calculateDirectIllumiunation(vec3 wo, vec3 n)
{
	vec3 wi = normalize(viewSpaceLightPosition - viewSpacePosition);
	if (dot(n,wi) <= 0) {
		return vec3(0);
	}
	float d = distance(viewSpaceLightPosition, viewSpacePosition);
	vec3 li = point_light_intensity_multiplier * point_light_color * (1 / pow(d,2));

	vec3 diffuse_term = material_color * texture2D(colorMap, texCoord.xy).xyz * (1.0 / PI) * abs(dot(n,wi)) * li;

	vec3 wh = normalize(wi+wo);
	float s = material_shininess;

	float fresnel = material_fresnel + (1 - material_fresnel) * pow(1 - dot(wh, wi),5);
	float mfDistribution = ((material_shininess+2)/(2*PI)) * pow(abs(dot(n, wh)), material_shininess);
	float whwo = 2 * ((dot(n, wh) * dot(n, wo)) / dot(wo, wh));
    float whwi = 2 * ((dot(n, wh) * dot(n, wi)) / dot(wo, wh));
    float masking = min(1, min(whwo, whwi));

	float brdf = (fresnel * mfDistribution * masking) / (4 * dot(n, wo) * dot(n, wi));

	vec3 dielectric_term = brdf * dot(n, wi) * li + (1 - fresnel) * diffuse_term;
	vec3 metal_term = brdf * material_color * texture2D(colorMap, texCoord.xy).xyz * dot(n,wi) * li;
	vec3 microfacet_term = material_metalness * metal_term + (1 - material_metalness) * dielectric_term;

	return material_reflectivity * microfacet_term + (1 - material_reflectivity) * diffuse_term;
}

vec3 calculateIndirectIllumination(vec3 wo, vec3 n)
{
	vec3 worldSpaceNormal = mat3(viewInverse) * n;
    vec3 dir = normalize(worldSpaceNormal.xyz);
    float theta = acos(max(-1.0f, min(1.0f, dir.y)));
    float phi = atan(dir.z, dir.x);
    if (phi < 0.0f) {
        phi = phi + 2.0f * PI;
    }
	vec2 lookup = vec2(phi / (2.0 * PI), theta / PI);
	vec4 irradiance = environment_multiplier * texture(irradianceMap, lookup);
	vec3 diffuse_term = material_color * texture2D(colorMap, texCoord.xy).xyz * (1.0f/PI) * irradiance.xyz;

	vec3 wi = normalize(reflect(-wo,n));
    vec3 wh = normalize(wi+wo);

    float roughness = sqrt(sqrt(2.0f/(material_shininess+2)));
    dir = normalize(mat3(viewInverse) * wi);
    theta = acos(max(-1.0f, min(1.0f, dir.y)));
    phi = atan(dir.z, dir.x);
    if (phi < 0.0f) {
        phi = phi + 2.0f * PI;
    }
    lookup = vec2(phi / (2.0 * PI), theta / PI);

    vec3 li = environment_multiplier * textureLod(reflectionMap, lookup, roughness * 7.0f).xyz;

    float fresnel = material_fresnel + (1 - material_fresnel) * pow((1.0f - dot(wh,wi)),5);
    vec3 dialetic_term = fresnel * li + (1-fresnel) * diffuse_term;
    vec3 metal_term = fresnel * material_color * texture2D(colorMap, texCoord.xy).xyz * li;
    vec3 microfacet_term = material_metalness * metal_term + (1-material_metalness) * dialetic_term;

    vec3 indirect_illum = material_reflectivity * microfacet_term + (1-material_reflectivity) * diffuse_term;

	return indirect_illum;
}

void main()
{
	float visibility = 1.0;
	float attenuation = 1.0;

	vec3 wo = -normalize(viewSpacePosition);
	vec3 n = normalize(viewSpaceNormal);

	// Direct illumination
	vec3 direct_illumination_term = visibility * calculateDirectIllumiunation(wo, n);

	// Indirect illumination
	vec3 indirect_illumination_term = calculateIndirectIllumination(wo, n);

	///////////////////////////////////////////////////////////////////////////
	// Add emissive term. If emissive texture exists, sample this term.
	///////////////////////////////////////////////////////////////////////////
	vec3 emission_term = material_emission * material_color * texture2D(colorMap, texCoord.xy).xyz;
	if(has_emission_texture == 1)
	{
		emission_term = texture(emissiveMap, texCoord).xyz;
	}

	vec3 shading = direct_illumination_term + indirect_illumination_term + emission_term;

	fragmentColor = vec4(shading, 1.0);
	return;
}
