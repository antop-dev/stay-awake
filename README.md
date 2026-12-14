# StayAwake

초경량 Windows 트레이 유틸리티입니다. 실행하면 알림 영역에만 등록되고 기본 활성 상태에서 50초마다 F15 키 입력을 보내 유휴 타이머가 만료되지 않도록 합니다.

## 기능

- 트레이 아이콘을 더블클릭하거나 우클릭 메뉴의 `활성화` 항목으로 ON/OFF 전환
- ON/OFF 상태를 아이콘, 툴팁, 메뉴 체크 표시로 구분
- 우클릭 메뉴에서 종료
- 중복 실행은 조용히 종료
- Explorer 재시작 시 트레이 아이콘 복원
- 설정 파일이나 설치 프로그램 없이 단일 실행 파일 사용

가상 키 입력을 차단하는 보안 정책이나 강제 잠금 정책이 있는 환경에서는 동작이 제한될 수 있습니다. 일부 앱이 F15 입력을 처리할 수도 있으므로, 필요하지 않을 때는 트레이 메뉴에서 비활성화하세요.

## 라이선스

MIT License로 배포되는 **완전 무료** 소프트웨어입니다. 개인은 물론 회사·업무 환경에서도 비용이나 별도 허가 없이 자유롭게 사용·복사·수정·배포할 수 있습니다. 전문은 [LICENSE](LICENSE)를 참고하세요.

실행 파일 속성의 `자세히` 탭에도 같은 정보가 들어 있습니다(저작권: `MIT License`, 설명: `StayAwake`).

## 빌드

이 프로젝트는 **Windows 전용 실행 파일**을 만듭니다. 빌드 방법은 두 가지입니다.

| 환경 | 툴체인 | 프리셋 | 산출물 |
|---|---|---|---|
| Windows | MSVC (Visual Studio 2022) | `msvc` | `build/msvc/Release/StayAwake.exe` |
| macOS | MinGW-w64 교차 컴파일 | `mingw` | `build/StayAwake.exe` |

공통 요구 사항: **CMake 3.21 이상**, C++17 지원 컴파일러. 두 프리셋 모두 `CMakePresets.json`에 정의되어 있으며 `cmake --list-presets`로 확인할 수 있습니다.

> macOS·Linux에서 네이티브 빌드를 시도하면 `CMakeLists.txt`가 의도적으로 `FATAL_ERROR`를 냅니다. macOS에서는 반드시 아래 MinGW 교차 빌드 절차를 사용하세요.

---

### Windows + MSVC

#### 1. 사전 준비

- **Visual Studio 2022** 또는 **Build Tools for Visual Studio 2022** 설치 시 워크로드에서 **"C++를 사용한 데스크톱 개발"** 을 선택합니다. 이 워크로드에 MSVC 컴파일러, Windows SDK(리소스 컴파일러 `rc.exe` 포함), CMake가 함께 들어 있습니다.
- Visual Studio 없이 설치하려면 winget을 사용할 수 있습니다.

  ```powershell
  winget install --id Microsoft.VisualStudio.2022.BuildTools -e
  winget install --id Kitware.CMake -e
  ```

- 설치 확인:

  ```powershell
  cmake --version
  ```

  CMake가 Visual Studio에 번들된 것만 있다면 **"x64 Native Tools Command Prompt for VS 2022"** 또는 **Developer PowerShell for VS 2022**에서 명령을 실행하세요. 별도로 설치한 CMake를 PATH에 두었다면 일반 PowerShell에서도 동작합니다.

#### 2. 빌드

프로젝트 루트에서 실행합니다.

```powershell
cmake --preset msvc
cmake --build build/msvc --config Release
```

- `msvc` 프리셋은 생성기 `Visual Studio 17 2022`, 아키텍처 `x64`, 빌드 디렉터리 `build/msvc`를 사용합니다.
- Visual Studio 생성기는 다중 구성(multi-config)이므로 **구성은 설정 단계가 아니라 빌드 단계에서** `--config Release`로 지정합니다. 디버그 빌드는 `--config Debug`를 사용하세요.
- 정적 CRT(`/MT`, 디버그는 `/MTd`), `/O1 /GS- /Gy`, `/OPT:REF /OPT:ICF` 옵션이 자동 적용되어 런타임 DLL 없이 동작하는 작은 exe가 나옵니다.

#### 3. 결과 확인

```powershell
dir build\msvc\Release\StayAwake.exe
.\build\msvc\Release\StayAwake.exe
```

실행하면 창 없이 트레이에만 아이콘이 등록됩니다.

#### 4. 다시 빌드 / 정리

```powershell
cmake --build build/msvc --config Release --clean-first
Remove-Item -Recurse -Force build\msvc   # 완전 초기화
```

#### 5. Visual Studio IDE로 열기

`cmake --preset msvc` 실행 후 생성된 `build/msvc/StayAwake.sln`을 열어 IDE에서 빌드·디버깅할 수 있습니다.

---

### macOS + MinGW-w64 교차 빌드

macOS에서 Windows용 exe를 만듭니다. 빌드와 정적 검사는 macOS에서 가능하지만, **실행 검증은 Windows에서만** 할 수 있습니다.

#### 1. 사전 준비

Homebrew로 CMake와 MinGW-w64 툴체인을 설치합니다.

```sh
brew install cmake mingw-w64
```

설치 확인(세 명령 모두 경로가 출력되어야 합니다):

```sh
cmake --version
x86_64-w64-mingw32-g++ --version
x86_64-w64-mingw32-windres --version
```

`cmake/mingw-w64-x86_64.cmake` 툴체인 파일이 위 두 크로스 도구를 각각 C++ 컴파일러와 리소스 컴파일러로 지정합니다. Homebrew가 아닌 경로에 설치했다면 해당 파일의 컴파일러 경로를 환경에 맞게 수정하세요.

#### 2. 빌드

프로젝트 루트에서 실행합니다.

```sh
cmake --preset mingw
cmake --build build --parallel
```

- `mingw` 프리셋은 생성기 `Unix Makefiles`, 빌드 디렉터리 `build`, `CMAKE_BUILD_TYPE=Release`를 사용합니다. 단일 구성 생성기이므로 `--config` 옵션은 필요 없습니다.
- `-Os -ffunction-sections -fdata-sections`, `-municode -mwindows -s -static -Wl,--gc-sections` 옵션이 적용되어 콘솔 창 없는 GUI 서브시스템 exe가 정적 링크로 생성됩니다.

#### 3. 결과 확인

```sh
file build/StayAwake.exe
ls -l build/StayAwake.exe
x86_64-w64-mingw32-objdump -p build/StayAwake.exe | awk '/DLL Name:/{print $3}'
```

기대값:

- `PE32+ executable (GUI) x86-64, for MS Windows`
- 크기 200KB 미만(현재 약 52KB)
- 임포트 DLL이 `KERNEL32.dll`, `USER32.dll`, `SHELL32.dll`과 `api-ms-win-crt-*` 시스템 DLL뿐이며 `libgcc_s_seh-1.dll`, `libstdc++-6.dll` 등 런타임 DLL 의존이 없음

#### 4. 다시 빌드 / 정리

```sh
cmake --build build --clean-first --parallel
rm -rf build   # 완전 초기화
```

#### 5. 아이콘 다시 생성(선택)

아이콘을 수정하려면 외부 라이브러리 없이 동작하는 생성 스크립트를 실행합니다. `assets/icon_on.ico`, `assets/icon_off.ico`가 갱신되고 미리보기는 `temp/`에 저장됩니다.

```sh
python3 tools/make_icons.py
```

이후 반드시 다시 빌드해야 새 아이콘이 exe 리소스에 포함됩니다.

#### 6. Windows로 옮겨 실행

생성된 `build/StayAwake.exe`를 Windows 10/11 x64로 복사해 더블클릭하면 됩니다. 설치나 관리자 권한은 필요 없습니다. 인터넷을 거쳐 전달한 경우 SmartScreen 경고가 뜰 수 있으므로 파일 속성에서 차단을 해제하세요.

---

### 빌드 문제 해결

| 증상 | 원인 / 해결 |
|---|---|
| `StayAwake is a Windows-only application...` | macOS에서 툴체인 없이 설정함. `cmake --preset mingw`로 툴체인 파일을 지정해 다시 설정하세요. |
| `Could not find compiler set in environment variable CMAKE_RC_COMPILER` | MinGW `windres`가 없거나 PATH에 없음. `brew install mingw-w64` 후 `build` 디렉터리를 지우고 다시 설정하세요. |
| `No CMAKE_CXX_COMPILER could be found` (Windows) | 일반 터미널에서 실행함. Developer PowerShell/x64 Native Tools 프롬프트에서 다시 실행하세요. |
| 프리셋 변경이 반영되지 않음 | CMake 캐시가 남은 경우입니다. 해당 빌드 디렉터리를 삭제 후 다시 설정하세요. |
| 빌드는 되는데 exe가 콘솔 창을 띄움 | GUI 서브시스템 설정이 빠진 경우입니다. `add_executable(... WIN32 ...)`와 MinGW의 `-mwindows`가 유지되는지 확인하세요. |

## Windows 수동 검증 체크리스트

- 앱 시작 시 활성 아이콘과 `StayAwake - 활성` 툴팁이 표시되는지 확인
- 아이콘 더블클릭 또는 `활성화` 메뉴로 ON/OFF를 전환하고 아이콘·툴팁·체크 표시가 일치하는지 확인
- 두 번째 실행 시 새 아이콘이나 사용자 팝업 없이 프로세스가 종료되는지 확인
- Explorer를 재시작한 뒤 아이콘이 다시 나타나는지 확인
- 종료 메뉴를 선택한 뒤 아이콘이 제거되고 프로세스가 종료되는지 확인
- OFF 상태에서 50초 주기의 F15 입력이 중지되는지 확인

## 산출물 기준

MinGW·MSVC 산출물 모두 GUI 서브시스템의 PE32+ x86-64여야 하고, 정적 CRT 링크로 Windows 시스템 DLL 외 런타임 DLL을 요구하지 않아야 합니다. 목표 파일 크기는 200KB 미만이며 현재 MinGW 빌드는 약 52KB입니다. 확인 명령은 위 "결과 확인" 항목을 참고하세요.