//*********************************************************
//
// Copyright (c) Microsoft. All rights reserved.
// This code is licensed under the MIT License (MIT).
// THIS CODE IS PROVIDED *AS IS* WITHOUT WARRANTY OF
// ANY KIND, EITHER EXPRESS OR IMPLIED, INCLUDING ANY
// IMPLIED WARRANTIES OF FITNESS FOR A PARTICULAR
// PURPOSE, MERCHANTABILITY, OR NON-INFRINGEMENT.
//
//*********************************************************

// A constant buffer that stores per-mesh data.
cbuffer ModelConstantBuffer : register(b0)
{
    float4x4      modelToWorld;
    min16float4x4 modelToWorld_normal;
    min16float4   colorFadeFactor;
};

// Per-pixel data.
struct PixelShaderInput
{
    min16float4 screenPos   : SV_POSITION;
    min16float3 worldPos    : POSITION0;
    min16float3 worldNorm   : NORMAL0;
    min16float3 color       : COLOR0;
    uint        idx         : TEXCOORD0;
};

min16float main(PixelShaderInput input) : SV_DEPTH
{
    //Don't do anything at all. Just render to the depth buffer.
	return input.screenPos[2];
}
