#pragma once

#include <windows.h>

// 절전 방지 타이머를 시작한다. 이후 hwnd로 WM_TIMER(TIMER_KEEPALIVE)가 주기적으로 온다.
void KeepAwakeStart(HWND hwnd);
// 절전 방지 타이머를 멈춘다.
void KeepAwakeStop(HWND hwnd);
// 가짜 키 입력을 한 번 보내 시스템의 유휴 타이머를 초기화한다.
void KeepAwakePulse();
