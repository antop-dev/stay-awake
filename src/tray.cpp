#include "tray.h"

#include <shellapi.h>

namespace {

// 이 프로그램이 등록하는 트레이 아이콘의 ID(아이콘이 하나뿐이라 고정값).
constexpr UINT TRAY_ICON_ID = 1;

// 현재 상태에 맞는 아이콘을 고른다. 리소스 아이콘이 없으면 기본 앱 아이콘을 쓴다.
HICON CurrentIcon(const AppState& state) {
    const HICON icon = state.active ? state.iconOn : state.iconOff;
    return icon != nullptr ? icon : LoadIconW(nullptr, IDI_APPLICATION);
}

// Shell_NotifyIconW에 넘길 구조체를 만든다.
// 아이콘 소유자는 broadcastHwnd이므로 트레이 이벤트(WM_APP_TRAY)도 그 창으로 온다.
NOTIFYICONDATAW CreateNotifyIconData(const AppState& state) {
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = state.broadcastHwnd;
    data.uID = TRAY_ICON_ID;
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    data.uCallbackMessage = WM_APP_TRAY;
    data.hIcon = CurrentIcon(state);
    lstrcpynW(data.szTip,
              state.active ? L"StayAwake - 활성" : L"StayAwake - 비활성",
              ARRAYSIZE(data.szTip));
    return data;
}

} // namespace

bool TrayInitialize(AppState& state) {
    // 메뉴 구성: [활성화(체크 토글)] / 구분선 / [종료]
    state.menu = CreatePopupMenu();
    if (state.menu == nullptr ||
        !AppendMenuW(state.menu, MF_STRING, IDM_TOGGLE, L"활성화") ||
        !AppendMenuW(state.menu, MF_SEPARATOR, 0, nullptr) ||
        !AppendMenuW(state.menu, MF_STRING, IDM_EXIT, L"종료")) {
        TrayCleanup(state);
        return false;
    }

    TrayUpdateMenu(state);
    if (!TrayAdd(state)) {
        TrayCleanup(state);
        return false;
    }
    return true;
}

bool TrayAdd(AppState& state) {
    NOTIFYICONDATAW data = CreateNotifyIconData(state);
    const bool added = Shell_NotifyIconW(NIM_ADD, &data) != FALSE;
    if (added) {
        state.trayAdded = true;
    }
    return added;
}

void TrayUpdate(const AppState& state) {
    if (!state.trayAdded) {
        return;
    }

    // 콜백 메시지는 그대로 두고 아이콘과 툴팁만 바꾼다.
    NOTIFYICONDATAW data = CreateNotifyIconData(state);
    data.uFlags = NIF_ICON | NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &data);
}

void TrayUpdateMenu(const AppState& state) {
    if (state.menu != nullptr) {
        CheckMenuItem(state.menu,
                      IDM_TOGGLE,
                      MF_BYCOMMAND | (state.active ? MF_CHECKED : MF_UNCHECKED));
    }
}

void TrayRemove(AppState& state) {
    if (!state.trayAdded) {
        return;
    }

    // 삭제할 때는 hWnd와 uID만 있으면 아이콘을 식별할 수 있다.
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = state.broadcastHwnd;
    data.uID = TRAY_ICON_ID;
    Shell_NotifyIconW(NIM_DELETE, &data);
    state.trayAdded = false;
}

void TrayCleanup(AppState& state) {
    // 각 핸들을 해제한 뒤 nullptr로 바꿔 두므로 여러 번 호출해도 이중 해제가 일어나지 않는다.
    TrayRemove(state);
    if (state.menu != nullptr) {
        DestroyMenu(state.menu);
        state.menu = nullptr;
    }
    if (state.iconOn != nullptr) {
        DestroyIcon(state.iconOn);
        state.iconOn = nullptr;
    }
    if (state.iconOff != nullptr) {
        DestroyIcon(state.iconOff);
        state.iconOff = nullptr;
    }
}

void TrayShowMenu(const AppState& state) {
    if (state.menu == nullptr || state.broadcastHwnd == nullptr) {
        return;
    }

    POINT cursor{};
    if (!GetCursorPos(&cursor)) {
        return;
    }

    // 메뉴 바깥을 클릭했을 때 메뉴가 닫히려면 소유 창이 포그라운드여야 한다.
    SetForegroundWindow(state.broadcastHwnd);
    // TPM_RETURNCMD: 메뉴가 WM_COMMAND를 보내지 않고 선택한 명령 ID를 반환한다(취소 시 0).
    const UINT command = TrackPopupMenu(state.menu,
                                        TPM_RIGHTBUTTON | TPM_RETURNCMD,
                                        cursor.x,
                                        cursor.y,
                                        0,
                                        state.broadcastHwnd,
                                        nullptr);
    // 트레이 메뉴를 두 번째로 열 때 바로 닫히는 문제를 피하기 위한 Microsoft 권장 우회 방법.
    PostMessageW(state.broadcastHwnd, WM_NULL, 0, 0);
    // 선택한 명령은 메인(메시지 전용) 창으로 넘겨 한곳에서 처리한다.
    if (command != 0) {
        PostMessageW(state.hwnd, WM_COMMAND, MAKEWPARAM(command, 0), 0);
    }
}

void TrayHandleCallback(const AppState& state, LPARAM event) {
    // 기본(버전 0) 트레이 방식에서는 lParam에 마우스 메시지가 그대로 들어온다.
    switch (LOWORD(event)) {
    case WM_LBUTTONDBLCLK:
        // 더블클릭: 활성/비활성 전환
        PostMessageW(state.hwnd, WM_COMMAND, MAKEWPARAM(IDM_TOGGLE, 0), 0);
        break;
    case WM_RBUTTONUP:
    case WM_CONTEXTMENU:
        // 우클릭(또는 키보드 메뉴 키): 컨텍스트 메뉴 표시
        TrayShowMenu(state);
        break;
    default:
        break;
    }
}
