#pragma once

#include <string>
#include "ImGuiDescHeap.h"

// ImGui rendering heap desc global.
inline ImguiDescHeapAllocator ImguiHeapAlloc;

enum class UIWindowFlags : int
{
    None                = 0,
    Overlay             = 1 << 0,
    SceneLoadMessage    = 1 << 1,
    
    // Can be removed later
    DemoUI              = 1 << 2,
};

class UIBase
{
public:
    UIBase();
    
    void RenderUI();
    void InitImgui();
    bool HasInitialized() const { return bInitialized; }
    
    const float& GetDpiScale() const { return DpiScaling; } 
    
    // Scene Log Window
    void SceneLogAddLine(std::string& LogLine);
    void SceneLogClear();
    
private:
    // UI Functions
    void WindowMenuBar();
    void ShowInfoOverlay();
    void ShowSceneLoadMessage();
    
    // UX Functions
    void ViewportDrag();

    // Change Scene
    bool OpenSceneBrowser();

    // UI Helpers
    const bool HasWindowFlag(UIWindowFlags Flag) const;
    
private:
    // Globals
    bool bInitialized = false;
    int ActiveWindowFlags = 0;
    
    // UI Scaling
    float DpiScaling = 1.0f;
    float ImguiUIScaling = 1.0f;
    
    // Scene Load Log
    ImGuiTextBuffer     SceneLogBuffer;
    ImVector<int>       SceneLogLineOffsets; // Index to lines offset. We maintain this with AddLog() calls.
};
