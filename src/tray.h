#pragma once

#include "app_state.h"

// 팝업 메뉴를 만들고 트레이 아이콘을 등록한다. 실패하면 정리 후 false.
bool TrayInitialize(AppState& state);
// 트레이 아이콘을 등록한다. 탐색기 재시작 후 다시 등록할 때도 쓴다.
bool TrayAdd(AppState& state);
// 현재 활성 상태에 맞게 아이콘과 툴팁을 갱신한다.
void TrayUpdate(const AppState& state);
// "활성화" 메뉴 항목의 체크 표시를 현재 상태와 맞춘다.
void TrayUpdateMenu(const AppState& state);
// 트레이 아이콘을 제거한다.
void TrayRemove(AppState& state);
// 트레이 아이콘, 메뉴, 아이콘 핸들을 모두 해제한다. 여러 번 호출해도 안전하다.
void TrayCleanup(AppState& state);
// 마우스 커서 위치에 컨텍스트 메뉴를 띄운다.
void TrayShowMenu(const AppState& state);
// WM_APP_TRAY 메시지로 들어온 트레이 이벤트를 처리한다.
void TrayHandleCallback(const AppState& state, LPARAM event);
