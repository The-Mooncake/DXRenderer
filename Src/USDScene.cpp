#include "USDScene.h"

#include "MainWindow.h"
#include "RenderMesh.h"
#include "Camera.h"
#include <nvtx3/nvtx3.hpp>

// USD
#include <iostream>

#include "UIBase.h"
#include "pxr/usd/usd/stage.h"
#include "pxr/usd/usdGeom/xform.h"
#include "pxr/usd/usdGeom/sphere.h"
#include "pxr/usd/sdf/path.h"
#include "pxr/usd/usd/primRange.h"
#include "pxr/usd/usdGeom/xformCommonAPI.h"

// Useful USD References: https://github.com/LittleCoinCoin/OpenUSD-setup-vcpkg-template/blob/main/OpenUSD-setup-vcpkg/src/main.cpp

using namespace pxr;

USDScene::USDScene()
{
    MainCamera = std::make_shared<Camera>();
}

    
// Example files.
void USDScene::LoadExampleTri()         { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\Triangle.usda").string()); } 
void USDScene::LoadExampleQuadTri()     { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\QuadTriangulated.usda").string()); } 
void USDScene::LoadExampleQuad()        { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\Quad.usda").string()); } 
void USDScene::LoadExampleCubeTri()     { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\CubeTriangulated.usda").string()); } 
void USDScene::LoadExampleCube()        { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\Cube.usda").string()); }
void USDScene::LoadFaceAndTri()         { LoadScene(G_MainWindow->GetRootDirectory().concat("\\Meshes\\FaceAndTri.usda").string()); }

void USDScene::AddLog(std::string Message, bool NewLine)
{
    Message = NewLine ? Message + "\n" : Message;
    G_MainWindow->UI->SceneLogAddLine(Message);
}

void USDScene::LoadScene(const std::string& Path)
{
    nvtx3::scoped_range r{ "Load USD Scene" };
    G_MainWindow->UI->SceneLogClear();
    
    AddLog(std::string("Opening USD Scene: '" + Path + "'"));
    if (Path.empty()) { return; } 
    Stage = UsdStage::Open(Path); 
    if (Stage == nullptr)
    {
        AddLog(std::string("Error USD scene failed to open!" + Path));
        return;
    }
    
    TfToken UpAxis;  
    Stage->GetMetadata(UsdGeomTokens->upAxis, &UpAxis);
    bIsYUp = (UpAxis == UsdGeomTokens->y);
    AddLog(std::string("Up Axis: " + UpAxis.GetString()));
    
    UsdPrimRange Prims = Stage->Traverse();  
    for (UsdPrim Prim : Prims)
    {
        if (!Prim.IsValid()) { continue; }
        
        SdfPath PrimPath = Prim.GetPath();
        TfToken Type = Prim.GetTypeName();
        
        AddLog(std::string("Prim name: " + Prim.GetName().GetString()));
        AddLog(std::string("Path: " + PrimPath.GetString()));
        AddLog(std::string("Type: " + Type.GetString() + "\n")); // With a double line return.
        
        if (Type == TfToken("Xform"))
        {
            AddLog(std::string("Processing Xform...")); 
        }
        else if (Type == TfToken("Mesh"))
        {
            std::shared_ptr<RenderMesh> Mesh = std::make_shared<RenderMesh>(this);
            if (Mesh->Load(Prim))
            {
                Meshes.emplace_back(Mesh);
            }
        }
        else
        {
            AddLog(std::string("Processing unsupported type: " + Prim.GetTypeName().GetString()));
        }
    }
}

void USDScene::ClearScene()
{
    if (Stage != nullptr) { Stage.Reset(); }
    Meshes.clear();
}

