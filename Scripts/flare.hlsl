// The game's existing flash pattern, halo texture and distance/angle fade.
// The police strobes use daylight strength independently of the world preset.
Texture2D halo : register(t1);
Texture2D pattern : register(t2);
SamplerState shapeSampler : register(s0);
SamplerState flashSampler : register(s1);
cbuffer Frame : register(b2) { float4 clockData; };

float4 main(float4 screen : SV_Position, float4 uv : TEXCOORD0) : SV_Target {
    float3 shape = halo.Sample(shapeSampler, uv.xy).rgb;
    float4 pulse = pattern.Sample(flashSampler, float2(clockData.x * 0.22, 0.5));
    float3 tint = 10.0 * shape.r;
#ifdef BLUE
    tint.b = 80.0 - 70.0 * shape.r;
    float flash = pulse.b;
#else
    tint.r = 40.0 - 30.0 * shape.r;
    float flash = pulse.r;
#endif
    return float4(shape * tint * (flash * uv.z), 0);
}
