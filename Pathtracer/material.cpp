#include "material.h"
#include "sampling.h"

namespace pathtracer
{
///////////////////////////////////////////////////////////////////////////
// A Lambertian (diffuse) material
///////////////////////////////////////////////////////////////////////////
vec3 Diffuse::f(const vec3& wi, const vec3& wo, const vec3& n)
{
	if(dot(wi, n) <= 0.0f)
		return vec3(0.0f);
	if(!sameHemisphere(wi, wo, n))
		return vec3(0.0f);
	return (1.0f / M_PI) * color;
}

vec3 Diffuse::sample_wi(vec3& wi, const vec3& wo, const vec3& n, float& p)
{
	vec3 tangent = normalize(perpendicular(n));
	vec3 bitangent = normalize(cross(tangent, n));
	vec3 sample = cosineSampleHemisphere();
	wi = normalize(sample.x * tangent + sample.y * bitangent + sample.z * n);
	if(dot(wi, n) <= 0.0f)
		p = 0.0f;
	else
		p = max(0.0f, dot(n, wi)) / M_PI;
	return f(wi, wo, n);
}

float BlinnPhong::fresnel(const vec3& wi, const vec3& wo)
{
	vec3 wh = normalize(wi + wo);
	return R0 + (1 - R0) * pow(1 - dot(wh, wi), 5);
}

float BlinnPhong::mfDistribution(const vec3& wi, const vec3& wo, const vec3& n)
{
	vec3 wh = normalize(wi + wo);
	float s = shininess;
	return ((s + 2) / (2 * M_PI)) * pow(abs(dot(n, wh)), s);
}

float BlinnPhong::masking(const vec3& wi, const vec3& wo, const vec3& n)
{
	vec3 wh = normalize(wi + wo);
	float whwo = 2 * ((dot(n, wh) * dot(n, wo)) / dot(wo, wh));
	float whwi = 2 * ((dot(n, wh) * dot(n, wi)) / dot(wo, wh));
	return min(1.0f, min(whwo, whwi));
}

///////////////////////////////////////////////////////////////////////////
// A Blinn Phong Dielectric Microfacet BRFD
///////////////////////////////////////////////////////////////////////////
vec3 BlinnPhong::refraction_brdf(const vec3& wi, const vec3& wo, const vec3& n)
{
	vec3 wh = normalize(wi + wo);
	float fresnel = R0 + (1 - R0) * pow(1 - dot(wh, wi), 5);
	return (1 - fresnel) * refraction_layer->f(wi, wo, n);
}
vec3 BlinnPhong::reflection_brdf(const vec3& wi, const vec3& wo, const vec3& n)
{
	if (dot(n, wi) <= 0) {
		return vec3(0);
	}

	float f = fresnel(wi, wo);
	float mfd = mfDistribution(wi, wo, n);
	float m = masking(wi, wo, n);

	float brdf = (f * mfd * m) / (4 * dot(n, wo) * dot(n, wi));
	return vec3(brdf);
}

vec3 BlinnPhong::f(const vec3& wi, const vec3& wo, const vec3& n)
{
	return reflection_brdf(wi, wo, n) * (1 - transparency) + refraction_brdf(wi, wo, n) * transparency;
}

vec3 BlinnPhong::sample_wi(vec3& wi, const vec3& wo, const vec3& n, float& p)
{
	vec3 tangent = normalize(perpendicular(n));
	vec3 bitangent = normalize(cross(tangent, n));
	float phi = 2.0f * M_PI * randf();
	float cos_theta = pow(randf(), 1.0f / (shininess + 1));
	float sin_theta = sqrt(max(0.0f, 1.0f - cos_theta * cos_theta));
	vec3 wh = normalize(sin_theta * cos(phi) * tangent +
		sin_theta * sin(phi) * bitangent +
		cos_theta * n);
	if (dot(wo, n) <= 0.0f) return vec3(0.0f);

	if (randf() < 0.5 || !refraction_layer) {
		// Sample a direction based on the Microfacet brdf
		p = (shininess + 1) * pow(abs(dot(n, wh)), shininess) / (2 * M_PI);
		wi = reflect(-wo, wh);
		p = p / (4 * abs(dot(wo, wh)));
		p = p * 0.5f;
		return reflection_brdf(wi, wo, n);
	}
	else {
		// Sample a direction for the underlying layer
		vec3 brdf = refraction_layer->sample_wi(wi, wo, n, p);
		p = p * 0.5f;

		// We need to attenuate the refracted brdf with (1 - F)
		float fresnel = R0 + (1.0f - R0) * pow(1.0f - abs(dot(wh, wi)), 5.0f);
		return (1 - fresnel) * brdf;
	}
}

///////////////////////////////////////////////////////////////////////////
// A Blinn Phong Metal Microfacet BRFD (extends the BlinnPhong class)
///////////////////////////////////////////////////////////////////////////
vec3 BlinnPhongMetal::refraction_brdf(const vec3& wi, const vec3& wo, const vec3& n)
{
	return vec3(0.0f);
}
vec3 BlinnPhongMetal::reflection_brdf(const vec3& wi, const vec3& wo, const vec3& n)
{
	return BlinnPhong::reflection_brdf(wi, wo, n) * color;
};

///////////////////////////////////////////////////////////////////////////
// A Linear Blend between two BRDFs
///////////////////////////////////////////////////////////////////////////
vec3 LinearBlend::f(const vec3& wi, const vec3& wo, const vec3& n)
{
	//?
	return bsdf0->f(wi, wo, n) * w + bsdf1->f(wi, wo, n) * (1 - w);
}

vec3 LinearBlend::sample_wi(vec3& wi, const vec3& wo, const vec3& n, float& p)
{
	vec3 brdf;
	if (randf() <= w) {
		brdf = bsdf0->sample_wi(wi, wo, n, p);
		p *= w;
	}
	else {
		brdf = bsdf1->sample_wi(wi, wo, n, p);
		p *= (1 - w);
	}
	return brdf;
}

///////////////////////////////////////////////////////////////////////////
// A perfect specular refraction.
///////////////////////////////////////////////////////////////////////////
} // namespace pathtracer