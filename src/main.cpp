// StayAwake: 시스템 트레이에 상주하면서 주기적으로 가짜 키 입력을 보내
// 화면 꺼짐·잠금·자리 비움 전환을 막는 Windows 프로그램.
//
// 창 구성
//   - hwnd          : 메시지 전용 창(HWND_MESSAGE). 타이머와 메뉴 명령을 처리한다.
//   - broadcastHwnd : 보이지 않는 최상위 창. 트레이 아이콘을 소유하고
//                     "TaskbarCreated" 브로드캐스트를 받는다.
// 두 창은 같은 윈도우 클래스(WindowProc)를 공유하고, 어느 창인지는 hwnd 값으로 구분한다.

#include "app_state.h"
#include "keepawake.h"
#include "tray.h"

namespace {

// 탐색기(작업 표시줄)가 다시 시작될 때 브로드캐스트되는 메시지 ID.
// 탐색기가 재시작되면 트레이 아이콘이 사라지므로 이 메시지를 받으면 다시 등록한다.
UINT taskbarCreatedMessage = 0;

// 활성 상태를 바꾸고 타이머, 트레이 아이콘, 메뉴 체크 표시를 한 번에 맞춘다.
void SetActive(AppState& state, bool active) {
    state.active = active;
    if (active) {
        KeepAwakeStart(state.hwnd);
    } else {
        KeepAwakeStop(state.hwnd);
    }
    TrayUpdate(state);
    TrayUpdateMenu(state);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<AppState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    // 창이 만들어질 때 CreateWindowExW의 마지막 인자(&state)를 창에 연결해 둔다.
    // WM_NCCREATE 이전에 오는 메시지에서는 state가 nullptr일 수 있으므로 아래에서 항상 확인한다.
    if (message == WM_NCCREATE) {
        const auto* createInfo = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<AppState*>(createInfo->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
    }

    // 탐색기 재시작 → 트레이 아이콘 다시 등록. (등록된 메시지 ID라 switch에 넣을 수 없다.)
    if (taskbarCreatedMessage != 0 && message == taskbarCreatedMessage &&
        state != nullptr && hwnd == state->broadcastHwnd) {
        TrayAdd(*state);
        return 0;
    }

    switch (message) {
    case WM_APP_INSTANCE_SIGNAL:
        // 다른 인스턴스가 실행을 시도했다는 알림. 현재는 따로 하는 일 없이 무시한다.
        return 0;
    case WM_APP_TRAY:
        // 트레이 아이콘 클릭 이벤트(broadcastHwnd로 들어온다).
        if (state != nullptr) {
            TrayHandleCallback(*state, lParam);
        }
        return 0;
    case WM_COMMAND:
        // 트레이 메뉴에서 넘어온 명령(hwnd로 들어온다).
        if (state != nullptr) {
            switch (LOWORD(wParam)) {
            case IDM_TOGGLE:
                SetActive(*state, !state->active);
                return 0;
            case IDM_EXIT:
                // 메인 창을 없애면 WM_DESTROY에서 나머지 정리와 메시지 루프 종료가 이어진다.
                TrayCleanup(*state);
                DestroyWindow(state->hwnd);
                return 0;
            default:
                break;
            }
        }
        break;
    case WM_TIMER:
        // 주기적으로 가짜 입력을 보내 유휴 상태 진입을 막는다.
        if (state != nullptr && wParam == TIMER_KEEPALIVE && state->active) {
            KeepAwakePulse();
        }
        return 0;
    case WM_CLOSE:
        // 브로드캐스트 창만 닫히는 경우에는 그 창만 없애고 프로그램은 계속 실행한다.
        if (state != nullptr && hwnd == state->broadcastHwnd) {
            state->broadcastHwnd = nullptr;
            DestroyWindow(hwnd);
            return 0;
        }
        // 메인 창이 닫히면 트레이를 정리하고 종료 절차를 시작한다.
        if (state != nullptr) {
            TrayCleanup(*state);
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (state != nullptr && hwnd == state->hwnd) {
            // 메인 창 파괴: 타이머와 트레이를 정리하고, 남은 브로드캐스트 창도 없앤 뒤 종료한다.
            KeepAwakeStop(hwnd);
            TrayCleanup(*state);
            state->hwnd = nullptr;
            if (state->broadcastHwnd != nullptr) {
                // 재진입한 WM_DESTROY가 다시 이 창을 없애려 하지 않도록 먼저 nullptr로 바꾼다.
                const HWND broadcastWindow = state->broadcastHwnd;
                state->broadcastHwnd = nullptr;
                DestroyWindow(broadcastWindow);
            }
            PostQuitMessage(0);
        } else if (state != nullptr && hwnd == state->broadcastHwnd) {
            state->broadcastHwnd = nullptr;
        }
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

// 이미 실행 중인 인스턴스의 메인 창을 찾아 알림 메시지를 보낸다.
// 먼저 실행된 쪽이 뮤텍스는 만들었지만 아직 창을 만들지 못했을 수 있어서
// 25ms 간격으로 최대 20번(약 0.5초) 다시 찾는다.
void NotifyExistingInstance() {
    for (int attempt = 0; attempt < 20; ++attempt) {
        // 메시지 전용 창은 FindWindow로는 찾을 수 없고, 부모를 HWND_MESSAGE로 지정해야 찾을 수 있다.
        const HWND existingWindow = FindWindowExW(
            HWND_MESSAGE, nullptr, WINDOW_CLASS_NAME, nullptr);
        if (existingWindow != nullptr) {
            PostMessageW(existingWindow, WM_APP_INSTANCE_SIGNAL, 0, 0);
            return;
        }
        Sleep(25);
    }
}

bool RegisterMainWindowClass(HINSTANCE instance) {
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = WINDOW_CLASS_NAME;
    return RegisterClassExW(&windowClass) != 0;
}

// 단일 인스턴스 뮤텍스를 놓고 핸들을 닫는다.
void ReleaseInstanceMutex(AppState& state) {
    if (state.mutex != nullptr) {
        ReleaseMutex(state.mutex);
        CloseHandle(state.mutex);
        state.mutex = nullptr;
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    // 1) 단일 인스턴스 확인: 같은 이름의 뮤텍스가 이미 있으면 기존 인스턴스에 알리고 종료한다.
    HANDLE mutex = CreateMutexW(nullptr, TRUE, MUTEX_NAME);
    if (mutex == nullptr) {
        return 1;
    }

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        NotifyExistingInstance();
        CloseHandle(mutex);
        return 0;
    }

    // 2) 상태 초기화와 아이콘 로드. LR_DEFAULTSIZE로 시스템 기본 아이콘 크기에 맞춰 불러온다.
    AppState state{};
    state.mutex = mutex;
    state.iconOn = reinterpret_cast<HICON>(LoadImageW(
        instance, MAKEINTRESOURCEW(IDI_APP_ON), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
    state.iconOff = reinterpret_cast<HICON>(LoadImageW(
        instance, MAKEINTRESOURCEW(IDI_APP_OFF), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
    if (state.iconOn == nullptr || state.iconOff == nullptr) {
        TrayCleanup(state);  // 둘 중 하나만 로드된 경우 그 아이콘을 해제한다.
        ReleaseInstanceMutex(state);
        return 1;
    }

    // 3) 탐색기 재시작 알림 메시지 ID를 등록한다.
    taskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");
    if (taskbarCreatedMessage == 0) {
        TrayCleanup(state);
        ReleaseInstanceMutex(state);
        return 1;
    }

    // 4) 윈도우 클래스 등록과 창 생성.
    if (!RegisterMainWindowClass(instance)) {
        TrayCleanup(state);
        ReleaseInstanceMutex(state);
        return 1;
    }

    // 메인 창: 화면에 보이지 않고 메시지만 받는 메시지 전용 창.
    const HWND hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        WINDOW_CLASS_NAME,
        L"StayAwake",
        0,
        0, 0, 0, 0,
        HWND_MESSAGE,
        nullptr,
        instance,
        &state);
    if (hwnd == nullptr) {
        UnregisterClassW(WINDOW_CLASS_NAME, instance);
        ReleaseInstanceMutex(state);
        return 1;
    }
    state.hwnd = hwnd;

    // 브로드캐스트 수신 창: 부모가 없는 최상위 창이라 "TaskbarCreated"를 받을 수 있다.
    // WS_VISIBLE이 없고 크기가 0이며 WS_EX_TOOLWINDOW라 화면과 작업 표시줄에 나타나지 않는다.
    const HWND broadcastHwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        WINDOW_CLASS_NAME,
        L"StayAwake.BroadcastWindow",
        0,
        0, 0, 0, 0,
        nullptr,
        nullptr,
        instance,
        &state);
    if (broadcastHwnd == nullptr) {
        // WM_DESTROY에서 PostQuitMessage 등의 종료 처리가 돌지 않도록 먼저 연결을 끊는다.
        state.hwnd = nullptr;
        DestroyWindow(hwnd);
        UnregisterClassW(WINDOW_CLASS_NAME, instance);
        ReleaseInstanceMutex(state);
        return 1;
    }

    state.broadcastHwnd = broadcastHwnd;

    // 5) 트레이 메뉴와 아이콘 등록.
    if (!TrayInitialize(state)) {
        DestroyWindow(hwnd);  // WM_DESTROY에서 브로드캐스트 창도 함께 정리된다.
        UnregisterClassW(WINDOW_CLASS_NAME, instance);
        ReleaseInstanceMutex(state);
        return 1;
    }

    // 6) 실행하자마자 절전 방지를 켠다.
    SetActive(state, true);

    // 7) 메시지 루프. GetMessageW는 WM_QUIT이면 0, 오류면 -1을 반환한다.
    MSG message{};
    int result = 0;
    while ((result = static_cast<int>(GetMessageW(&message, nullptr, 0, 0))) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    // 8) 정리 후 종료. 정상 종료면 PostQuitMessage에 넘긴 값(wParam)을 종료 코드로 쓴다.
    UnregisterClassW(WINDOW_CLASS_NAME, instance);
    ReleaseInstanceMutex(state);
    return result == -1 ? 1 : static_cast<int>(message.wParam);
}
