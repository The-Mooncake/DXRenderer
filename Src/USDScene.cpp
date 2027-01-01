#include "USDScene.h"

#include "MainWindow.h"
#include "RenderMesh.h"
#include "Camera.h"
#include <nvtx3/nvtx3.hpp>

// USD
#include <iostream>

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

void USDScene::LoadScene(const std::string& Path)
{
    nvtx3::scoped_range r{ "Load USD Scene" };

    if (Path.empty()) { return; } 
    Stage = UsdStage::Open(Path); 
    if (Stage == nullptr) { return; }
    
    TfToken UpAxis;  
    Stage->GetMetadata(UsdGeomTokens->upAxis, &UpAxis);
    bIsYUp = (UpAxis == UsdGeomTokens->y);
    
    UsdPrimRange Prims = Stage->TraverseAll();  
    
    for (UsdPrim Prim : Prims)
    {
        if (!Prim.IsValid()) { continue; }
        
        SdfPath PrimPath = Prim.GetPath();
        TfToken Type = Prim.GetTypeName();
        
        std::cout << "Prim name: " << Prim.GetName() << std::endl;
        std::cout << "Path: " << PrimPath << std::endl;
        std::cout << "Type: " << Type << std::endl;
        std ::cout << "\n";
        
        if (Type == TfToken("Xform"))
        {
            std::cout << "Processing Xform..." << "\n";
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
            std::cout << "Processing unsupported type: " << Prim.GetTypeName() << "\n";
        }
    }
}

void USDScene::ClearScene()
{
    if (Stage != nullptr) { Stage.Reset(); }
    Meshes.clear();
}

