#pragma once

#include <windows.h>
#include "resource.h"

// 트레이 아이콘에서 보내는 마우스/키보드 이벤트를 받는 콜백 메시지.
constexpr UINT WM_APP_TRAY = WM_APP + 1;
// 두 번째 실행된 인스턴스가 이미 떠 있는 인스턴스에게 보내는 알림 메시지.
constexpr UINT WM_APP_INSTANCE_SIGNAL = WM_APP + 2;
// 절전 방지 입력을 주기적으로 보내는 타이머 ID.
constexpr UINT TIMER_KEEPALIVE = 1;
// 트레이 컨텍스트 메뉴 명령 ID.
constexpr UINT IDM_TOGGLE = 101;
constexpr UINT IDM_EXIT = 102;
// 절전 방지 입력 간격(50초). 가장 짧은 화면 꺼짐/잠금 시간(1분)보다 짧아야 한다.
constexpr UINT PULSE_INTERVAL_MS = 50'000;
// 중복 실행 방지용 뮤텍스 이름. "Local\" 접두사라서 로그인 세션 단위로만 단일 인스턴스를 보장한다.
constexpr wchar_t MUTEX_NAME[] = L"Local\\StayAwake.SingleInstance";
// 두 창(메시지 전용 창, 브로드캐스트 수신 창)이 함께 쓰는 윈도우 클래스 이름.
constexpr wchar_t WINDOW_CLASS_NAME[] = L"StayAwake.HiddenMessageWindow";

// 프로그램 전체 상태. wWinMain의 지역 변수로 하나만 존재하며,
// 창 생성 시 lpCreateParams로 넘겨 GWLP_USERDATA에 포인터를 보관한다.
struct AppState {
    // 메시지 전용 창(HWND_MESSAGE). 타이머와 메뉴 명령(WM_COMMAND)을 처리한다.
    HWND hwnd = nullptr;
    // 보이지 않는 최상위 창. 메시지 전용 창은 브로드캐스트를 받지 못하므로
    // "TaskbarCreated" 수신과 트레이 아이콘 소유를 이 창이 담당한다.
    HWND broadcastHwnd = nullptr;
    // 단일 인스턴스 뮤텍스 핸들. 종료할 때 해제한다.
    HANDLE mutex = nullptr;
    // 활성/비활성 상태별 트레이 아이콘.
    HICON iconOn = nullptr;
    HICON iconOff = nullptr;
    // 트레이 우클릭 팝업 메뉴.
    HMENU menu = nullptr;
    // true이면 절전 방지 동작 중.
    bool active = true;
    // 트레이 아이콘이 실제로 등록되어 있는지 여부(NIM_MODIFY/NIM_DELETE 판단용).
    bool trayAdded = false;
};
