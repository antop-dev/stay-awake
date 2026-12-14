#include "keepawake.h"

#include "app_state.h"

void KeepAwakeStart(HWND hwnd) {
    // 같은 ID로 다시 호출하면 기존 타이머가 교체되므로 중복 호출해도 안전하다.
    SetTimer(hwnd, TIMER_KEEPALIVE, PULSE_INTERVAL_MS, nullptr);
}

void KeepAwakeStop(HWND hwnd) {
    KillTimer(hwnd, TIMER_KEEPALIVE);
}

void KeepAwakePulse() {
    // F15 키를 눌렀다 떼는 입력을 보낸다. 대부분의 키보드에 없는 키라서
    // 다른 프로그램 동작에는 영향을 주지 않으면서, Windows가 사용자 입력으로 인식해
    // 화면 꺼짐·잠금·메신저 "자리 비움" 전환을 막는다.
    // (SetThreadExecutionState는 화면 꺼짐만 막고 자리 비움 상태는 막지 못한다.)
    INPUT inputs[2]{};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_F15;

    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = VK_F15;
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(ARRAYSIZE(inputs), inputs, sizeof(INPUT));
}
