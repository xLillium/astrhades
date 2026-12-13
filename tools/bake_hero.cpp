// Optional offline asset step. The game itself has no glTF importer dependency.
#include <WickedEngine.h>
#include "ModelImporter.h"
#include "../src/steps.hpp"
#include <cstdio>
#include <filesystem>
#include <memory>

namespace {
constexpr char source[]="character_all_anims.glb";
constexpr char output[]="AshenVow.wiscene";
using namespace wi::scene;

bool valid(Scene& s){
    if(s.objects.GetCount()!=1||s.armatures.GetCount()!=1||s.humanoids.GetCount()!=1||
       s.meshes.GetCount()!=1||s.materials.GetCount()!=1||s.animations.GetCount()!=21)return false;
    auto& mesh=s.meshes[0];
    if(!mesh.IsSkinned()||mesh.vertex_positions.empty()||mesh.vertex_positions.size()!=mesh.vertex_tangents.size()||
       s.armatures[0].boneCollection.size()!=66||!s.Entity_FindByName("mixamorig:Head"))return false;
    for(int i=0;i<3;i++)if(!s.materials[0].textures[i].GetGPUResource())return false;
    for(const char* label:{"Idle","Walk","Walk (Alt)","Run","Attack"}){
        auto* clip=s.animations.GetComponent(s.Entity_FindByName(label));
        if(!clip||clip->channels.size()!=192||clip->end<=0)return false;
    }
    for(auto& ring:vow::steps::takes)for(auto label:ring){
        auto* clip=s.animations.GetComponent(s.Entity_FindByName(label));
        if(!clip||clip->channels.size()!=53||clip->end<=0)return false;
    }
    std::printf("%zu triangles, %zu vertices, 66 joints, 21 animation takes\n",
                mesh.indices.size()/3,mesh.vertex_positions.size());
    return true;
}
bool convert(bool verify){
    wi::resourcemanager::SetMode(wi::resourcemanager::Mode::EMBED_FILE_DATA);
    auto scene=std::make_unique<Scene>();
    auto& s=*scene;
    if(verify){
        wi::Archive ar(output,true,false);
        if(!ar.IsOpen())return false;
        s.Serialize(ar);
        return valid(s)&&s.Entity_FindByName("Ashen Vow")!=wi::ecs::INVALID_ENTITY;
    }
    if(!std::filesystem::is_regular_file(source))return false;
    ImportModel_GLTF(source,s);
    auto* name=s.names.GetComponent(s.Entity_FindByName(source));
    if(!name||!valid(s))return false;
    s.humanoids[0].SetLookAtEnabled(false);
    s.humanoids[0].SetRagdollDisabled(true);
    for(size_t i=0;i<s.animations.GetCount();++i)s.animations[i].Stop();
    s.Update(0);
    name->name="Ashen Vow";
    {
        wi::Archive out(output,false);
        if(!out.IsOpen())return false;
        out.SetCompressionEnabled(true);
        s.Serialize(out);
    }
    return std::filesystem::is_regular_file(output);
}
struct Baker final:wi::Application {
    bool verify=false,finished=false,success=false;
    void Update(float dt)override{
        if(!finished){
            success=convert(verify);
            finished=true;
        }
        wi::Application::Update(dt);
    }
} app;
}

int main(int argc,char** argv){
    app.verify=argc==2&&std::string(argv[1])=="--verify";
    const auto instance=GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance=instance;wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"AshenVow.HeroBake";
    if(!RegisterClassExW(&wc))return 1;
    auto win=CreateWindowExW(0,wc.lpszClassName,L"Ashen Vow",WS_POPUP,0,0,640,360,nullptr,nullptr,instance,nullptr);
    if(!win)return 1;
    wi::renderer::SetShaderSourcePath(WE_SHADER_DIR);
    wi::renderer::SetShaderPath(ASHEN_SHADER_CACHE);
    wi::jobsystem::Initialize(6);
    app.allow_hdr=false;
    app.swapChain.desc.vsync=false;
    app.SetWindow(win);
    MSG message{};
    auto start=GetTickCount64();
    while(!app.finished&&GetTickCount64()-start<120000){
        while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&message);DispatchMessageW(&message);
        }
        app.Run();
    }
    wi::initializer::WaitForInitializationsToFinish();
    wi::jobsystem::ShutDown();
    wi::graphics::GetDevice()->WaitForGPU();
    if(!app.success){
        std::fprintf(stderr,"Hero %s failed. Check the source mesh, rig and textures.\n",app.verify?"validation":"import");
        return 2;
    }
    std::printf("%s %s\n",app.verify?"Verified":"Baked",output);
    return 0;
}
