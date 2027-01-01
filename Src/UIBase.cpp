#include "UIBase.h"

// Project Includes
#include "pch.h"
#include "Camera.h"
#include "Renderer.h"
#include "MainWindow.h"
#include "USDScene.h"

// ImGui 
#include "imgui.h"
#include "ImGuiDescHeap.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx12.h"

// Windows - Open File Dialog
#include <Windows.h>
#include <string>
#include <shobjidl.h>
#include <shobjidl_core.h>

UIBase::UIBase()
{
    ActiveWindowFlags |= static_cast<int>(UIWindowFlags::Overlay);
}

void UIBase::InitImgui()
{
    IMGUI_CHECKVERSION();
    
    ImGui_ImplWin32_EnableDpiAwareness();
    DpiScaling = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));
    
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking support.
    
    ImGui::StyleColorsDark();
    
    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(DpiScaling * ImguiUIScaling); // Only for scaling ui not window mappings.
    
    // Setup Platform/Renderer backends
    std::unique_ptr<Renderer>& R = G_MainWindow->RendererDX;
    
    ImGui_ImplDX12_InitInfo init_info = {};
    init_info.Device = R.get()->Device.Get();
    init_info.CommandQueue = R.get()->CmdQueue.Get();
    init_info.NumFramesInFlight = 1;
    init_info.RTVFormat = R.get()->FrameBufferFormat; 
    init_info.SrvDescriptorHeap = R.get()->ImguiSrvBufferHeap.Get();

    init_info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle) { return ImguiHeapAlloc.Alloc(out_cpu_handle, out_gpu_handle); };
    init_info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle) { return ImguiHeapAlloc.Free(cpu_handle, gpu_handle); };
    if (!ImGui_ImplWin32_Init(G_MainWindow->GetHWND()))
    {
        MessageBoxW(nullptr, L"Failed to initialise ImGui Win32!", L"Error", MB_OK);
        PostQuitMessage(1);
        return;
    }
    if (!ImGui_ImplDX12_Init(&init_info))
    {
        MessageBoxW(nullptr, L"Failed to Initialise ImGui DX12!", L"Error", MB_OK);
        PostQuitMessage(1);
        return;
    }
    
    bInitialized = true;
}

void UIBase::RenderUI()
{
    // Start the Dear ImGui frame
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();

    // Set the display size to the window size.
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(
        static_cast<float>(G_MainWindow->RendererDX->Width),
        static_cast<float>(G_MainWindow->RendererDX->Height) );

    ImGui::NewFrame();

    ViewportDrag();

    // Start drawing UI
    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
    WindowMenuBar();
    
    if (HasWindowFlag(UIWindowFlags::Overlay)) { ShowInfoOverlay(); }
    if (HasWindowFlag(UIWindowFlags::SceneLoadMessage)) { ShowSceneLoadMessage(); }
    if (HasWindowFlag(UIWindowFlags::DemoUI)) { ImGui::ShowDemoWindow(); }

}

void UIBase::WindowMenuBar()
{
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open", "Ctrl+O")) {
                // Open work here...
                OpenSceneBrowser();
            }
            if (ImGui::MenuItem("Show Info Overlay", nullptr, HasWindowFlag(UIWindowFlags::Overlay)))
            {
                ActiveWindowFlags ^= static_cast<int>(UIWindowFlags::Overlay);
            }            
            if (ImGui::MenuItem("Show Scene Load Message", nullptr, HasWindowFlag(UIWindowFlags::SceneLoadMessage)))
            {
                ActiveWindowFlags ^= static_cast<int>(UIWindowFlags::SceneLoadMessage);
            }
            if (ImGui::MenuItem("Show Demo Window", nullptr, HasWindowFlag(UIWindowFlags::DemoUI)))
            {
                ActiveWindowFlags ^= static_cast<int>(UIWindowFlags::DemoUI);
            }
            if (ImGui::MenuItem("Exit")) {
                PostQuitMessage(0);
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void UIBase::ShowInfoOverlay()
{
    bool OpenValue = true;
    bool* p_open = &OpenValue;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_size;

    static int location = 0;
    ImGuiIO& io = ImGui::GetIO();
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    if (location >= 0)
    {
        const float PAD = 10.0f;
        ImVec2 work_pos = viewport->WorkPos; // Use work area to avoid menu-bar/task-bar, if any!
        work_size = viewport->WorkSize;
        ImVec2 window_pos, window_pos_pivot;
        window_pos.x = (location & 1) ? (work_pos.x + work_size.x - PAD) : (work_pos.x + PAD);
        window_pos.y = (location & 2) ? (work_pos.y + work_size.y - PAD) : (work_pos.y + PAD);
        window_pos_pivot.x = (location & 1) ? 1.0f : 0.0f;
        window_pos_pivot.y = (location & 2) ? 1.0f : 0.0f;
        ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
        ImGui::SetNextWindowViewport(viewport->ID);
        window_flags |= ImGuiWindowFlags_NoMove;
    }
    else if (location == -2)
    {
        // Center window
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        window_flags |= ImGuiWindowFlags_NoMove;
    }
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background
    if (ImGui::Begin("Example: Simple overlay", p_open, window_flags))
    {
        ImGui::Text("Simple overlay\n" "(right-click to change position)");
        ImGui::Separator();
        ImGui::Text("Work Size: (%.1f,%.1f)", work_size.x, work_size.y);
        ImGui::Text("Dpi Scale: %.3f", viewport->DpiScale);
        if (ImGui::IsMousePosValid())
            ImGui::Text("Mouse Position: (%.1f,%.1f)", io.MousePos.x, io.MousePos.y);
        else
            ImGui::Text("Mouse Position: <invalid>");
        if (ImGui::BeginPopupContextWindow())
        {
            if (ImGui::MenuItem("Custom",       NULL, location == -1)) location = -1;
            if (ImGui::MenuItem("Center",       NULL, location == -2)) location = -2;
            if (ImGui::MenuItem("Top-left",     NULL, location == 0)) location = 0;
            if (ImGui::MenuItem("Top-right",    NULL, location == 1)) location = 1;
            if (ImGui::MenuItem("Bottom-left",  NULL, location == 2)) location = 2;
            if (ImGui::MenuItem("Bottom-right", NULL, location == 3)) location = 3;
            //if (p_open && ImGui::MenuItem("Close")) *p_open = false;
            ImGui::EndPopup();
        }
    }
    ImGui::End();
}

// Mostly taken from ImGui Examples.
void UIBase::ShowSceneLoadMessage()
{
    ImGui::Begin("Scene Load Log");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    
    if (ImGui::BeginChild("scrolling", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
    {
        const char* Buf = SceneLogBuffer.begin();
        const char* BufEnd = SceneLogBuffer.end();
    
        for (int LineNum = 0; LineNum < SceneLogLineOffsets.Size; LineNum++)
        {
            const char* LineStart = Buf + SceneLogLineOffsets[LineNum];
            const char* LineEnd = (LineNum + 1 < SceneLogLineOffsets.Size) ? (Buf + SceneLogLineOffsets[LineNum + 1] - 1) : BufEnd;
            ImGui::TextUnformatted(LineStart, LineEnd);
        }
    }
    
    ImGui::PopStyleVar();
    ImGui::EndChild();
    ImGui::End();
}

void UIBase::ViewportDrag()
{
    const bool bActive = ImGui::IsAnyItemActive() || ImGui::IsAnyItemHovered() || ImGui::IsAnyItemFocused();

    std::shared_ptr<Camera> Cam = G_MainWindow->Scene.get()->GetCamera();
    
    if (!bActive && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
    {
        // Rotate
        const float X = ImGui::GetIO().MouseDelta.x;
        const float Y = ImGui::GetIO().MouseDelta.y;
        Cam.get()->Rotate(X, Y);
    }

    if (!bActive && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
    {
        // Pan
        const float X = ImGui::GetIO().MouseDelta.x;
        const float Y = ImGui::GetIO().MouseDelta.y;
        Cam.get()->Pan(-X, -Y);   
    }

    if (!bActive && ImGui::IsMouseDragging(ImGuiMouseButton_Right))
    {
        // Zoom
        const float X = ImGui::GetIO().MouseDelta.x;
        const float Y = ImGui::GetIO().MouseDelta.y;

        float ZoomValue = std::abs(X) > std::abs(Y) ? X : -Y;
        Cam.get()->Zoom(ZoomValue);
    }
}

bool UIBase::OpenSceneBrowser()
{
    // Taken from Microsoft and github examples
    
    std::string SelectedFile;
    std::string SelectedPath;

    //  CREATE FILE OBJECT INSTANCE
    HRESULT HR = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(HR))
        return FALSE;

    // CREATE FileOpenDialog OBJECT
    IFileOpenDialog* FileOpenDialog;
    HR = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&FileOpenDialog));
    if (FAILED(HR)) {
        CoUninitialize();
        return FALSE;
    }

    DWORD DialogFlags;
    if (FAILED(FileOpenDialog->GetOptions(&DialogFlags)))
    {
        CoUninitialize();
        return FALSE;
    }

    if (FAILED(FileOpenDialog->SetOptions(DialogFlags | FOS_FORCEFILESYSTEM)))
    {
        CoUninitialize();
        return FALSE;
    }

    const COMDLG_FILTERSPEC SupportedFileTypes[] =
    {
            {L"USD (*.usda|*.usd)",       L"*.usda;*.usd"},
            {L"USD Asci (*.usda)",       L"*.usda"},
            {L"USD Binary (*.usd)",    L"*.usd"},
            {L"All Documents (*.*)",         L"*.*"}
    };

    if (FAILED(FileOpenDialog->SetFileTypes(ARRAYSIZE(SupportedFileTypes), SupportedFileTypes)))
    {
        CoUninitialize();
        return FALSE;
    }

    if (FAILED(FileOpenDialog->SetDefaultExtension(L"usda;usd")))
    {
        CoUninitialize();
        return FALSE;
    }
    
    IShellItem *DefaultFolder = NULL;
    std::filesystem::path MeshesPath = G_MainWindow->GetRootDirectory().concat("\\Meshes");
    LPCTSTR NativeDefaultFolderPath = MeshesPath.c_str(); 
    if (SUCCEEDED(SHCreateItemFromParsingName(NativeDefaultFolderPath, NULL, IID_PPV_ARGS(&DefaultFolder))))
    {
        if (FAILED(FileOpenDialog->SetFolder(DefaultFolder)))
        {
            CoUninitialize();
            return FALSE;
        }
    }
    
    //  SHOW OPEN FILE DIALOG WINDOW
    HR = FileOpenDialog->Show(NULL);
    if (FAILED(HR)) {
        FileOpenDialog->Release();
        CoUninitialize();
        return FALSE;
    }

    //  RETRIEVE FILE NAME FROM THE SELECTED ITEM
    IShellItem* SelectedFiles;
    HR = FileOpenDialog->GetResult(&SelectedFiles);
    if (FAILED(HR)) {
        FileOpenDialog->Release();
        CoUninitialize();
        return FALSE;
    }

    //  STORE AND CONVERT THE FILE NAME
    PWSTR SelectedPaths;
    HR = SelectedFiles->GetDisplayName(SIGDN_FILESYSPATH, &SelectedPaths);
    if (FAILED(HR)) {
        SelectedFiles->Release();
        FileOpenDialog->Release();
        CoUninitialize();
        return FALSE;
    }

    //  FORMAT AND STORE THE FILE PATH
    std::wstring Path(SelectedPaths);
    std::string Conversion(Path.begin(), Path.end());
    SelectedPath = Conversion;

    //  FORMAT STRING FOR EXECUTABLE NAME
    const size_t slash = SelectedPath.find_last_of("/\\");
    SelectedFile = SelectedPath.substr(slash + 1);

    //  SUCCESS, CLEAN UP
    CoTaskMemFree(SelectedPaths);
    SelectedFiles->Release();
    FileOpenDialog->Release();
    CoUninitialize();

    // Open Scene
    G_MainWindow->Scene->ClearScene();
    G_MainWindow->Scene->LoadScene(SelectedPath);
    G_MainWindow->RendererDX->SMPipe->ResetScene();
    
    return TRUE;
}

const bool UIBase::HasWindowFlag(UIWindowFlags Flag) const
{
    const int FlagValue = static_cast<int>(Flag);
    return (ActiveWindowFlags & FlagValue) == FlagValue;
}

void UIBase::SceneLogAddLine(std::string& LogLine)
{
    int OldSize = SceneLogBuffer.size();
    SceneLogBuffer.append(LogLine.c_str());
    
    for (int NewSize = SceneLogBuffer.size(); OldSize < NewSize; OldSize++)
    {
        if (SceneLogBuffer[OldSize] == '\n') { SceneLogLineOffsets.push_back(OldSize + 1); }
    }
}

void UIBase::SceneLogClear()
{
    SceneLogBuffer.clear();
    SceneLogLineOffsets.clear();
    SceneLogLineOffsets.push_back(0);
}

