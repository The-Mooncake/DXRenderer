#pragma once

#include <string>


//Usd
#include "pxr/usd/usd/stage.h"


class USDScene
{
public:
    USDScene();

    void LoadScene(const std::string& Path);
    void ClearScene();

    const std::vector<std::shared_ptr<class RenderMesh>> GetMeshes() const { return Meshes; }
    const std::shared_ptr<class Camera> GetCamera() const { return MainCamera; }
    
    const bool IsYUp() const { return bIsYUp; }
    
    // Example files.
    void LoadExampleTri(); 
    void LoadExampleQuadTri();
    void LoadExampleQuad(); 
    void LoadExampleCubeTri(); 
    void LoadExampleCube();
    void LoadFaceAndTri();

private:
    // USD Objects
    pxr::UsdStageRefPtr Stage;

    // Render Scene Objects
    std::vector<std::shared_ptr<class RenderMesh>> Meshes;
    std::shared_ptr<class Camera> MainCamera;
    
    bool bIsYUp = true;
    
    void AddLog(std::string Message, bool NewLine = true);
};
