#pragma once
#pragma push_macro("interface")
#undef interface
#define interface struct
#include <wrl/client.h>
#pragma pop_macro("interface")
#include <vector>
#include <cstring>
#include <cstdint>
#include <algorithm>
namespace zero_menu {
// Live blur stays entirely on the GPU: downsample, then separable seven-tap passes.
inline Microsoft::WRL::ComPtr<IDirect3DTexture9> backdrop;
inline Microsoft::WRL::ComPtr<IDirect3DPixelShader9> blur_shader;
inline Microsoft::WRL::ComPtr<IDirect3DTexture9> blur_buffers[2];
inline UINT blur_width=0,blur_height=0;
inline D3DFORMAT blur_format=D3DFMT_UNKNOWN;
inline void release_backdrop() {
    backdrop.Reset();blur_buffers[0].Reset();blur_buffers[1].Reset();blur_shader.Reset();
    blur_width=blur_height=0;blur_format=D3DFMT_UNKNOWN;
}
inline void capture(IDirect3DDevice9* device) {
    using Microsoft::WRL::ComPtr;
    if(!blur_shader) {
        constexpr const char* code=
            "sampler2D scene:register(s0);float4 step:register(c0);"
            "float4 main(float2 uv:TEXCOORD0):COLOR{float4 c=0;"
            "c+=tex2D(scene,uv-step.xy*3);c+=tex2D(scene,uv-step.xy*2);"
            "c+=tex2D(scene,uv-step.xy);c+=tex2D(scene,uv);"
            "c+=tex2D(scene,uv+step.xy);c+=tex2D(scene,uv+step.xy*2);"
            "c+=tex2D(scene,uv+step.xy*3);return float4(c.rgb/7,1);}";
        ComPtr<ID3DXBuffer> compiled,errors;
        if(FAILED(D3DXCompileShader(code,UINT(strlen(code)),nullptr,nullptr,"main","ps_2_0",0,&compiled,&errors,nullptr)))return;
        if(FAILED(device->CreatePixelShader(static_cast<const DWORD*>(compiled->GetBufferPointer()),&blur_shader)))return;
    }
    ComPtr<IDirect3DSurface9> source,resolved,original_target,original_depth;
    if(FAILED(device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&source)))return;
    D3DSURFACE_DESC desc{};if(FAILED(source->GetDesc(&desc)))return;
    const UINT w=(std::max)(1u,desc.Width/8),h=(std::max)(1u,desc.Height/8);
    if(w!=blur_width||h!=blur_height||desc.Format!=blur_format) {
        backdrop.Reset();blur_buffers[0].Reset();blur_buffers[1].Reset();
        for(auto& buffer:blur_buffers)
            if(FAILED(device->CreateTexture(w,h,1,D3DUSAGE_RENDERTARGET,desc.Format,D3DPOOL_DEFAULT,&buffer,nullptr)))return;
        blur_width=w;blur_height=h;blur_format=desc.Format;
    }
    if(!blur_buffers[0]||!blur_buffers[1])return;
    if(desc.MultiSampleType!=D3DMULTISAMPLE_NONE) {
        if(FAILED(device->CreateRenderTarget(desc.Width,desc.Height,desc.Format,D3DMULTISAMPLE_NONE,0,FALSE,&resolved,nullptr)))return;
        if(FAILED(device->StretchRect(source.Get(),nullptr,resolved.Get(),nullptr,D3DTEXF_NONE)))return;
        source=resolved;
    }
    ComPtr<IDirect3DSurface9> surfaces[2];
    for(int i=0;i<2;++i)if(FAILED(blur_buffers[i]->GetSurfaceLevel(0,&surfaces[i])))return;
    if(FAILED(device->StretchRect(source.Get(),nullptr,surfaces[0].Get(),nullptr,D3DTEXF_LINEAR)))return;
    ComPtr<IDirect3DStateBlock9> state;
    if(FAILED(device->CreateStateBlock(D3DSBT_ALL,&state)))return;
    if(FAILED(device->GetRenderTarget(0,&original_target)))return;
    device->GetDepthStencilSurface(&original_depth);
    D3DVIEWPORT9 old_viewport{};device->GetViewport(&old_viewport);
    device->SetDepthStencilSurface(nullptr);
    device->SetVertexShader(nullptr);device->SetPixelShader(blur_shader.Get());
    device->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
    device->SetRenderState(D3DRS_ZENABLE,FALSE);device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    device->SetRenderState(D3DRS_SRGBWRITEENABLE,FALSE);device->SetRenderState(D3DRS_COLORWRITEENABLE,15);
    device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
    device->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);device->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
    device->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,FALSE);
    struct Vertex {float x,y,z,rhw,u,v;};
    const Vertex vertices[]={{-.5f,-.5f,0,1,0,0},{float(w)-.5f,-.5f,0,1,1,0},
                             {-.5f,float(h)-.5f,0,1,0,1},{float(w)-.5f,float(h)-.5f,0,1,1,1}};
    bool success=true;
    for(int pass=0;pass<6;++pass) {
        const int input=pass%2,output=1-input;
        device->SetTexture(0,nullptr);
        if(FAILED(device->SetRenderTarget(0,surfaces[output].Get()))){success=false;break;}
        const D3DVIEWPORT9 viewport{0,0,w,h,0,1};device->SetViewport(&viewport);
        device->SetTexture(0,blur_buffers[input].Get());
        const float direction[4]={pass%2?0.f:1.f/w,pass%2?1.f/h:0.f,0,0};
        device->SetPixelShaderConstantF(0,direction,1);
        if(FAILED(device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,vertices,sizeof(Vertex)))){success=false;break;}
    }
    device->SetTexture(0,nullptr);device->SetRenderTarget(0,original_target.Get());
    device->SetDepthStencilSurface(original_depth.Get());state->Apply();device->SetViewport(&old_viewport);
    if(success)backdrop=blur_buffers[0];
}
inline void shell(ImDrawList* draw,ImVec2 pos,ImVec2 size,float scale=1.f) {
    const ImVec2 end{pos.x+size.x,pos.y+size.y};
    if(backdrop) {
        const auto display=ImGui::GetIO().DisplaySize;
        draw->AddImageRounded((ImTextureID)(intptr_t)backdrop.Get(),pos,end,
            {pos.x/display.x,pos.y/display.y},{end.x/display.x,end.y/display.y},IM_COL32(255,255,255,210),28*scale);
    }
    draw->AddRectFilled(pos,end,IM_COL32(16,22,32,backdrop?110:155),28*scale);
    for(int y=16;y<int(size.y)-16;y+=7)for(int x=16;x<int(size.x)-16;x+=7)
        if(((unsigned(x)*374761393u+unsigned(y)*668265263u)&7)==0)
            draw->AddCircleFilled({pos.x+x,pos.y+y},.45f,IM_COL32(255,255,255,8));
    draw->AddRect({pos.x+.75f,pos.y+.75f},{end.x-.75f,end.y-.75f},IM_COL32(221,240,255,76),27.25f*scale,0,1.25f*scale);
}
}
