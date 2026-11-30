#include <raylib-cpp.hpp>

struct Light
{
	raylib::Vector3 Position;
	raylib::Vector3 Direction;
	raylib::Vector3 Color;
	float Strength;
};

Light InitLight() 
{
    Light light;
    light.Position = Vector3{ 0.0f, 10.0f, 10.0f };
    light.Direction = Vector3{ 0.0f, -1.0f, -1.0f };
    light.Color = Vector3{ 1.0f, 1.0f, 1.0f };
    light.Strength = 0.1f;
    return light;
}

Shader InitShader(Light &light) 
{
    Shader shader = LoadShader(
        "shaders/vertex_basic.glsl", 
        "shaders/fragment_basic.glsl"
    );

    int loc = GetShaderLocation(shader, "lightPos");
    SetShaderValue(shader, loc, &light.Position, SHADER_UNIFORM_VEC3);

    loc = GetShaderLocation(shader, "lightDir");
    SetShaderValue(shader, loc, &light.Direction, SHADER_UNIFORM_VEC3);

    loc = GetShaderLocation(shader, "ambientColor");
    SetShaderValue(shader, loc, &light.Color, SHADER_UNIFORM_VEC3);

    loc = GetShaderLocation(shader, "ambientStrength");
    SetShaderValue(shader, loc, &light.Strength, SHADER_ATTRIB_FLOAT);

    return shader;
}
