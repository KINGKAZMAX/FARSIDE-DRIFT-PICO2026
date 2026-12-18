// FARSIDE DRIFT — Spatial Shared-Space Companion (Unity 2022.3 LTS / Unity 6)
// Single-Pass Instanced Stereo VR Lunar Hologram Shader (URP & Built-in RP compatible)
// Uses UnityCG.cginc + CBUFFER_START(UnityPerMaterial) so it compiles cleanly with zero
// package dependency errors in both URP (SRP Batcher / SRPDefaultUnlit) and Built-in RP,
// while strictly honoring Android ARM64 Vulkan Single-Pass Instanced Stereo VR macros.

Shader "FarsideSpatial/LunarHologram"
{
    Properties
    {
        [Header(Base Lunar Surface)]
        _MainTex ("Lunar Albedo / Height (Optional)", 2D) = "white" {}
        _BaseColor ("Hologram Base Tint", Color) = (0.05, 0.14, 0.24, 0.72)
        _FarsideShadowTint ("Farside Occultation Tint", Color) = (0.02, 0.04, 0.09, 0.85)
        _SurfaceRelief ("Surface Texture Influence", Range(0.0, 1.0)) = 0.35

        [Header(Fresnel Hologram Rim)]
        [HDR] _FresnelColor ("Fresnel Edge Color", Color) = (0.22, 0.78, 1.0, 1.0)
        _FresnelPower ("Fresnel Power", Range(0.5, 8.0)) = 2.8
        _FresnelIntensity ("Fresnel Intensity", Range(0.0, 4.0)) = 1.65

        [Header(Lunar Rim Atmosphere)]
        [HDR] _RimColor ("Lunar Terminator Rim Color", Color) = (0.85, 0.94, 1.0, 1.0)
        _RimPower ("Lunar Rim Sharpness", Range(1.0, 10.0)) = 4.2
        _RimIntensity ("Lunar Rim Intensity", Range(0.0, 3.0)) = 1.15
        _SunDirection ("Solar Direction (World Space)", Vector) = (0.75, 0.28, -0.59, 0.0)

        [Header(Amber Telemetry Scanlines)]
        [HDR] _ScanlineColor ("Amber Scanline Color", Color) = (0.96, 0.62, 0.04, 1.0)
        _ScanlineFrequency ("Micro Scanline Density", Range(10.0, 240.0)) = 95.0
        _ScanlineSpeed ("Scanline Sweep Speed", Range(-5.0, 5.0)) = 0.85
        _ScanlineIntensity ("Scanline Intensity", Range(0.0, 2.5)) = 0.75
        _SweepBandWidth ("Amber Pulse Band Width", Range(0.02, 0.5)) = 0.14

        [Header(Orbital Graticule and Mission State)]
        _GridScale ("Lat/Lon Graticule Density", Range(4.0, 36.0)) = 12.0
        _GridIntensity ("Graticule Intensity", Range(0.0, 1.5)) = 0.38
        _RelayLockRatio ("Relay Mesh Lock (0..1)", Range(0.0, 1.0)) = 0.0
        _BlackoutAmount ("Farside Blackout Intensity (0..1)", Range(0.0, 1.0)) = 0.65
        _GlobalOpacity ("Global Hologram Opacity", Range(0.05, 1.0)) = 0.88
    }

    SubShader
    {
        Tags
        {
            "Queue" = "Transparent"
            "RenderType" = "Transparent"
            "IgnoreProjector" = "True"
            "ForceNoShadowCasting" = "True"
        }

        LOD 200
        Cull Back
        ZWrite Off
        Blend SrcAlpha OneMinusSrcAlpha

        Pass
        {
            Name "FarsideLunarHologramPass"

            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_instancing
            #pragma target 3.0

            #include "UnityCG.cginc"

            sampler2D _MainTex;

            CBUFFER_START(UnityPerMaterial)
                float4 _MainTex_ST;
                half4 _BaseColor;
                half4 _FarsideShadowTint;
                half _SurfaceRelief;

                half4 _FresnelColor;
                half _FresnelPower;
                half _FresnelIntensity;

                half4 _RimColor;
                half _RimPower;
                half _RimIntensity;
                float4 _SunDirection;

                half4 _ScanlineColor;
                half _ScanlineFrequency;
                half _ScanlineSpeed;
                half _ScanlineIntensity;
                half _SweepBandWidth;

                half _GridScale;
                half _GridIntensity;
                half _RelayLockRatio;
                half _BlackoutAmount;
                half _GlobalOpacity;
            CBUFFER_END

            struct appdata
            {
                float4 vertex : POSITION;
                float3 normal : NORMAL;
                float2 uv     : TEXCOORD0;
                UNITY_VERTEX_INPUT_INSTANCE_ID
            };

            struct v2f
            {
                float4 pos         : SV_POSITION;
                float2 uv          : TEXCOORD0;
                float3 worldPos    : TEXCOORD1;
                float3 worldNormal : TEXCOORD2;
                float3 localPos    : TEXCOORD3;
                UNITY_VERTEX_INPUT_INSTANCE_ID
                UNITY_VERTEX_OUTPUT_STEREO
            };

            v2f vert(appdata v)
            {
                v2f o;
                UNITY_SETUP_INSTANCE_ID(v);
                UNITY_INITIALIZE_OUTPUT(v2f, o);
                UNITY_TRANSFER_INSTANCE_ID(v, o);
                UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO(o);

                o.pos = UnityObjectToClipPos(v.vertex);
                o.uv = TRANSFORM_TEX(v.uv, _MainTex);
                o.worldPos = mul(unity_ObjectToWorld, v.vertex).xyz;
                o.worldNormal = UnityObjectToWorldNormal(v.normal);
                o.localPos = v.vertex.xyz;
                return o;
            }

            half ComputeGraticule(float2 uv, half density)
            {
                float2 scaled = uv * float2(density * 2.0, density);
                float2 gridFrac = abs(frac(scaled - 0.5) - 0.5);
                float2 lineWidth = max(fwidth(scaled) * 1.35, float2(0.012, 0.012));
                float2 lines = 1.0 - smoothstep(float2(0.0, 0.0), lineWidth, gridFrac);
                return saturate(max(lines.x, lines.y));
            }

            half4 frag(v2f i) : SV_Target
            {
                UNITY_SETUP_INSTANCE_ID(i);
                UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX(i);

                float3 normalWS = normalize(i.worldNormal);
                float3 viewDirWS = normalize(UnityWorldSpaceViewDir(i.worldPos));
                float sunLenSq = dot(_SunDirection.xyz, _SunDirection.xyz);
                float3 sunDirWS = sunLenSq > 1e-6 ? (_SunDirection.xyz * rsqrt(sunLenSq)) : float3(0.75, 0.28, -0.59);

                // 1. Base lunar relief & farside terminator shading
                half4 texSample = tex2D(_MainTex, i.uv);
                half luma = dot(texSample.rgb, half3(0.299h, 0.587h, 0.114h));
                half relief = lerp(1.0h, luma, _SurfaceRelief);

                half nDotL = dot(normalWS, sunDirWS);
                half sunMask = smoothstep(-0.18h, 0.35h, nDotL);
                half farsideMask = 1.0h - sunMask;

                half3 surfaceCol = lerp(_FarsideShadowTint.rgb, _BaseColor.rgb, sunMask) * relief;

                // 2. View-dependent Fresnel holographic shell (clamped away from 0 to avoid mobile GPU pow(0, p) NaN)
                half nDotV = saturate(dot(normalWS, viewDirWS));
                half oneMinusNdotV = max(1.0h - nDotV, 0.0001h);
                half fresnel = pow(oneMinusNdotV, _FresnelPower);

                // Shift Fresnel subtly from deep slate-cyan to locked bright cyan as relays lock 3/3
                half3 lockedCyan = half3(0.18h, 0.92h, 0.85h);
                half3 fresnelTint = lerp(_FresnelColor.rgb, lockedCyan, _RelayLockRatio * 0.55h);
                half3 fresnelTerm = fresnelTint * fresnel * _FresnelIntensity;

                // 3. Lunar terminator rim highlight (crescent sunlight scatter along limb)
                half rimFactor = pow(oneMinusNdotV, _RimPower) * saturate(nDotL * 0.65h + 0.55h);
                half3 lunarRimTerm = _RimColor.rgb * rimFactor * _RimIntensity;

                // 4. Amber horizontal micro-scanlines + vertical telemetry sweep band
                float scanCoord = i.localPos.y * _ScanlineFrequency - _Time.y * (_ScanlineSpeed * 4.0);
                half microScan = 0.5h + 0.5h * sin(scanCoord);
                microScan = pow(max(saturate(microScan), 0.0001h), 3.0h);

                float sweepPhase = frac(i.localPos.y * 0.65 - _Time.y * (_ScanlineSpeed * 0.22));
                half sweepDist = (half)abs(sweepPhase - 0.5);
                half sweepBand = 1.0h - smoothstep(0.0h, _SweepBandWidth, sweepDist);

                // Blackout intensifies amber warning scanlines; 3/3 relay lock softens toward calm telemetry
                half scanBoost = lerp(0.55h, 1.35h, _BlackoutAmount * (1.0h - _RelayLockRatio * 0.5h));
                half scanSignal = (microScan * 0.35h + sweepBand * 0.85h) * _ScanlineIntensity * scanBoost;
                half3 amberScanTerm = _ScanlineColor.rgb * scanSignal;

                // Subtle radio static shimmer during active farside blackout
                float staticWave = sin(i.localPos.y * 210.0 + _Time.y * 28.0) * sin(i.localPos.x * 130.0 - _Time.y * 19.0);
                half blackoutJitter = (half)saturate(staticWave * 0.5 + 0.5) * _BlackoutAmount * 0.08h;

                // 5. Procedural orbital lat/lon graticule
                half graticule = ComputeGraticule(i.uv, _GridScale) * _GridIntensity;
                half3 graticuleTerm = lerp(fresnelTint, _ScanlineColor.rgb, farsideMask * 0.45h) * graticule;

                // Composite final hologram RGB & alpha
                half3 finalRgb = surfaceCol + fresnelTerm + lunarRimTerm + amberScanTerm + graticuleTerm + (_ScanlineColor.rgb * blackoutJitter);

                half baseAlpha = lerp(_FarsideShadowTint.a, _BaseColor.a, sunMask);
                half rimAlpha = saturate(fresnel * 0.85h + rimFactor * 0.5h + sweepBand * 0.45h + graticule * 0.4h);
                half finalAlpha = saturate((baseAlpha * 0.58h + rimAlpha) * _GlobalOpacity);

                return half4(finalRgb, finalAlpha);
            }
            ENDCG
        }
    }

    FallBack Off
}
