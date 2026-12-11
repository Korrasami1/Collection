#version 420
///////////////////////////////////////////////////////////////////////////////
// Input vertex attributes
///////////////////////////////////////////////////////////////////////////////
layout(location = 0) in vec3 position;
layout(location = 2) in vec2 texCoordIn;

layout(binding = 1) uniform sampler2D heightTex;

///////////////////////////////////////////////////////////////////////////////
// Input uniform variables
///////////////////////////////////////////////////////////////////////////////

uniform mat4 normalMatrix;
uniform mat4 modelViewMatrix;
uniform mat4 modelViewProjectionMatrix;

///////////////////////////////////////////////////////////////////////////////
// Output to fragment shader
///////////////////////////////////////////////////////////////////////////////
out vec2 texCoord;
out vec3 viewSpacePosition;
out vec3 viewSpaceNormal;

vec3 calculateNormal(float height) {
	float height2, height3;
	height2 = texture2D(heightTex, texCoordIn.xy + vec2(0.01,0)).x;
	height3 = texture2D(heightTex, texCoordIn.xy + vec2(0,0.01)).x;

	vec3 pos1 = vec3(0,0,0), pos2 = vec3(0.01,0,0), pos3 = vec3(0,0,0.01);
	pos1.y += height;
	pos2.y += height2;
	pos3.y += height3;

	vec3 dista = pos2 - pos1;
    vec3 distb = pos3 - pos1;

	vec3 normal;

	//normal.x = dista.y * distb.z - dista.z * distb.y;
	//normal.y = dista.z * distb.x - dista.x * distb.z;
	//normal.z = dista.x * distb.y - dista.y * distb.x;



	normal = -normalize(cross(dista, distb));

    return normalize(normal);
}

void main()
{
	float height = texture2D(heightTex, texCoordIn.xy).x;
	vec4 pos = modelViewProjectionMatrix * vec4(position, 1.0);
	pos.y += height * 100;
	gl_Position = pos;

	viewSpaceNormal = (normalMatrix * vec4(calculateNormal(height), 0.0)).xyz;
	viewSpacePosition = (modelViewMatrix * vec4(position, 1.0)).xyz;

	texCoord = texCoordIn;
}
