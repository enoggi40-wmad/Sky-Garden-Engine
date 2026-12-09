////////////////////////////////////////////////////////////////////////////////
// Filename: systemclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "systemclass.h"
#include "DirectInputClass.h"  // DirectInput 키보드/마우스 입력
#include "AudioManager.h"      // DirectSound BGM (과제 3.3)
#include "EditorUI.h"

SystemClass::SystemClass()
{
    m_Input = 0;
    m_Graphics = 0;
    m_Fps = 0;
    m_Cpu = 0;
    m_Timer = 0;
}

SystemClass::SystemClass(const SystemClass& other)
{
}

SystemClass::~SystemClass()
{
}

bool SystemClass::Initialize()
{
    int screenWidth, screenHeight;
    bool result;

    // Initialize the width and height of the screen to zero before sending the variables into the function.
    screenWidth = 0;
    screenHeight = 0;

    // Initialize the windows api.
    InitializeWindows(screenWidth, screenHeight);

    // DirectInput 초기화 (윈도우 핸들이 생성된 후 실행)
    if (!DirectInputClass::Get().Initialize(m_hinstance, m_hwnd))
    {
        MessageBox(m_hwnd, L"Could not initialize DirectInput.", L"Error", MB_OK);
        return false;
    }

    // DirectSound 초기화 (윈도우 핸들이 생성된 후 실행)
    // 실패해도 소리만 안 나고 게임은 계속 실행되도록 false를 반환하지 않음
    if (!AudioManager::Get().Initialize(m_hwnd))
    {
        OutputDebugStringA("[Audio] DirectSound initialize failed. Running without sound.\n");
    }

    // Create the input object. This object will be used to handle reading the keyboard input from the user.
    m_Input = new InputClass;
    if (!m_Input)
    {
        return false;
    }

    // Initialize the input object.
    m_Input->Initialize();

    // Create the graphics object. This object will handle rendering all the graphics for this application.
    m_Graphics = new GraphicsClass;
    if (!m_Graphics)
    {
        return false;
    }

    // Initialize the graphics object.
    result = m_Graphics->Initialize(screenWidth, screenHeight, m_hwnd);
    if (!result)
    {
        return false;
    }

    // Create the fps object.
    m_Fps = new FpsClass;
    if (!m_Fps)
    {
        return false;
    }

    // Initialize the fps object.
    m_Fps->Initialize();

    // Create the cpu object.
    m_Cpu = new CpuClass;
    if (!m_Cpu)
    {
        return false;
    }

    // Initialize the cpu object.
    m_Cpu->Initialize();

    // Create the timer object.
    m_Timer = new TimerClass;
    if (!m_Timer)
    {
        return false;
    }

    // Initialize the timer object.
    result = m_Timer->Initialize();
    if (!result)
    {
        MessageBox(m_hwnd, L"Could not initialize the Timer object.", L"Error", MB_OK);
        return false;
    }

    return true;
}

void SystemClass::Shutdown()
{
    // Release the graphics object.
    if (m_Graphics)
    {
        m_Graphics->Shutdown();
        delete m_Graphics;
        m_Graphics = 0;
    }

    // DirectSound 해제
    // Graphics(SceneManager)가 먼저 정리되어 Scene의 AudioSource 버퍼가 모두 해제된 뒤에 장치를 해제
    AudioManager::Get().Shutdown();

    // Release the input object.
    if (m_Input)
    {
        delete m_Input;
        m_Input = 0;
    }

    // DirectInput 장치 해제 (윈도우 파괴 이전)
    DirectInputClass::Get().Shutdown();

    // Release the timer object.
    if (m_Timer)
    {
        delete m_Timer;
        m_Timer = 0;
    }

    // Release the cpu object.
    if (m_Cpu)
    {
        m_Cpu->Shutdown();
        delete m_Cpu;
        m_Cpu = 0;
    }

    // Release the fps object.
    if (m_Fps)
    {
        delete m_Fps;
        m_Fps = 0;
    }

    // Shutdown the window.
    ShutdownWindows();

    return;
}

void SystemClass::Run()
{
    MSG msg;
    bool done, result;

    // Initialize the message structure.
    ZeroMemory(&msg, sizeof(MSG));

    // Loop until there is a quit message from the window or the user.
    done = false;
    while (!done)
    {
        // Handle the windows messages.
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // If windows signals to end the application then exit out.
        if (msg.message == WM_QUIT)
        {
            done = true;
        }
        else
        {
            // Otherwise do the frame processing.
            result = Frame();
            if (!result)
            {
                done = true;
            }
        }
    }

    return;
}

bool SystemClass::Frame()
{
    bool result;

    m_Timer->Frame();
    m_Fps->Frame();
    m_Cpu->Frame();

    // Scene/Controller가 Update되기 전에 입력 상태를 한 번 갱신
    DirectInputClass::Get().Update();

    // Check if the user pressed escape and wants to exit the application.
    // 기존 InputClass를 유지하므로 VK_ESCAPE 사용도 유지.
    if (m_Input->IsKeyDown(VK_ESCAPE))
    {
        return false;
    }

    // Do the frame processing for the graphics object.
    result = m_Graphics->Frame(m_Fps->GetFps(), m_Cpu->GetCpuPercentage());
    if (!result)
    {
        return false;
    }

    return true;
}

LRESULT CALLBACK SystemClass::MessageHandler(HWND hwnd, UINT umsg, WPARAM wparam, LPARAM lparam)
{
    // ImGui에 먼저 메시지 전달 (클릭, 휠, 글자 입력 등)
    if (EditorUI::HandleWindowMessage(hwnd, umsg, wparam, lparam))
    {
        return true;
    }

    switch (umsg)
    {
        // Check if a key has been pressed on the keyboard.
    case WM_KEYDOWN:
    {
        // If a key is pressed send it to the input object so it can record that state.
        m_Input->KeyDown((unsigned int)wparam);
        return 0;
    }

    // Check if a key has been released on the keyboard.
    case WM_KEYUP:
    {
        // If a key is released then send it to the input object so it can unset the state for that key.
        m_Input->KeyUp((unsigned int)wparam);
        return 0;
    }

    // Any other messages send to the default message handler as our application won't make use of them.
    default:
    {
        return DefWindowProc(hwnd, umsg, wparam, lparam);
    }
    }
}

void SystemClass::InitializeWindows(int& screenWidth, int& screenHeight)
{
    WNDCLASSEX wc;
    DEVMODE dmScreenSettings;
    int posX, posY;

    // Get an external pointer to this object.
    ApplicationHandle = this;

    // Get the instance of this application.
    m_hinstance = GetModuleHandle(NULL);

    // Give the application a name.
    m_applicationName = L"Engine";

    // Setup the windows class with default settings.
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = m_hinstance;
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = m_applicationName;
    wc.cbSize = sizeof(WNDCLASSEX);

    // Register the window class.
    RegisterClassEx(&wc);

    // Determine the resolution of the clients desktop screen.
    screenWidth = GetSystemMetrics(SM_CXSCREEN);
    screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Setup the screen settings depending on whether it is running in full screen or in windowed mode.
    if (FULL_SCREEN)
    {
        // If full screen set the screen to maximum size of the users desktop and 32bit.
        memset(&dmScreenSettings, 0, sizeof(dmScreenSettings));
        dmScreenSettings.dmSize = sizeof(dmScreenSettings);
        dmScreenSettings.dmPelsWidth = (unsigned long)screenWidth;
        dmScreenSettings.dmPelsHeight = (unsigned long)screenHeight;
        dmScreenSettings.dmBitsPerPel = 32;
        dmScreenSettings.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

        // Change the display settings to full screen.
        ChangeDisplaySettings(&dmScreenSettings, CDS_FULLSCREEN);

        // Set the position of the window to the top left corner.
        posX = posY = 0;
    }
    else
    {
        // 에디터: 패널 놓을 공간이 필요해서 크게
        // 게임(PA3 제출): 기존 800x600 그대로
        screenWidth = EDITOR_ENABLED ? 1280 : 800;
        screenHeight = EDITOR_ENABLED ? 720 : 600;

        // Place the window in the middle of the screen.
        posX = (GetSystemMetrics(SM_CXSCREEN) - screenWidth) / 2;
        posY = (GetSystemMetrics(SM_CYSCREEN) - screenHeight) / 2;
    }

    // Create the window with the screen settings and get the handle to it.
    m_hwnd = CreateWindowEx(WS_EX_APPWINDOW, m_applicationName, m_applicationName,
        WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_POPUP,
        posX, posY, screenWidth, screenHeight, NULL, NULL, m_hinstance, NULL);

    // Bring the window up on the screen and set it as main focus.
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    SetFocus(m_hwnd);

    // Hide the mouse cursor.
    ShowCursor(false);

    return;
}

void SystemClass::ShutdownWindows()
{
    // Show the mouse cursor.
    ShowCursor(true);

    // Fix the display settings if leaving full screen mode.
    if (FULL_SCREEN)
    {
        ChangeDisplaySettings(NULL, 0);
    }

    // Remove the window.
    DestroyWindow(m_hwnd);
    m_hwnd = NULL;

    // Remove the application instance.
    UnregisterClass(m_applicationName, m_hinstance);
    m_hinstance = NULL;

    // Release the pointer to this class.
    ApplicationHandle = NULL;

    return;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
{
    switch (umessage)
    {
        // Check if the window is being destroyed.
    case WM_DESTROY:
    {
        PostQuitMessage(0);
        return 0;
    }

    // Check if the window is being closed.
    case WM_CLOSE:
    {
        PostQuitMessage(0);
        return 0;
    }

    // All other messages pass to the message handler in the system class.
    default:
    {
        return ApplicationHandle->MessageHandler(hwnd, umessage, wparam, lparam);
    }
    }
}
