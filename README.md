<div align="center">
<img src="desktop/shared/ui/icon.svg" width="72" alt="">

# Tab Group Sweep

**쌓인 Chrome 저장 그룹을 골라 한 번에 정리하세요.**

[Windows 다운로드](https://github.com/Bonnate/TabGroupSweep/releases/download/v2.1.0-beta.1/TabGroupSweep-2.1.0-beta.1-Windows.exe) · [Mac 다운로드](https://github.com/Bonnate/TabGroupSweep/releases/download/v2.1.0-beta.1/TabGroupSweep-2.1.0-beta.1-macOS.zip) · [검증 기록](docs/testing-2.1.md) · [개인정보](PRIVACY.md)

</div>

2.1부터 Chrome을 정상 종료한 뒤 저장소에서 선택한 그룹을 **하나의 일괄 작업**으로 삭제합니다. 마우스 좌표, 메뉴 탐색, 입력 자동화를 사용하지 않습니다. Windows 실행 파일과 macOS 공용 앱으로 제공하며 확장 설치와 손쉬운 사용 권한이 필요하지 않습니다.

| White | Black |
| --- | --- |
| ![화이트 화면 · 시작 화면](docs/native-light-2.1.jpg) | ![블랙 화면 · 시작 화면](docs/native-dark-2.1.jpg) |

## 사용

1. 저장하지 않은 Chrome 작업을 저장하고 앱에서 프로필을 선택하세요.
2. **Chrome 종료 후 읽기**를 누릅니다. 정상 종료를 요청한 뒤 저장 그룹을 읽습니다.
3. 이름 검색, ✅ 완료, ⌛ 대기, AI, 제외 이름 필터로 대상을 고릅니다. ✅ · ☑ · ✔ · ✓ 표기를 모두 인식합니다. 같은 이름도 개별 그룹으로 선택합니다.
4. **삭제 없이 점검** 또는 선택 그룹 삭제를 실행합니다. 삭제 전에 선택한 그룹과 소속 탭을 자동 백업하고, 한 번에 처리한 뒤 결과를 재확인합니다.
5. **백업·복원**에서 날짜와 그룹 이름을 확인하고 복원합니다. 같은 그룹이 이미 있으면 덮어쓰지 않습니다.

완료 후 Chrome 다시 열기를 선택하면 작업 후 브라우저가 다시 열립니다. 백업은 각 기기에 보관하고, 그룹 변경은 Chrome 자체 동기화를 통해 다른 기기에 반영됩니다. 앱 자체의 백업 클라우드는 없습니다.

블랙·화이트 테마, 한국어·English·日本語·简体中文·繁體中文을 지원합니다. Windows에서는 Segoe UI Emoji, Mac에서는 Apple Color Emoji를 사용합니다.

## 보호 동작

- 대상 Chrome이 실행 중이거나 LevelDB 독점 잠금을 얻지 못하면 중단합니다. 강제 종료하거나 잠금을 우회하지 않습니다. 종료 확인창이나 백그라운드 실행이 남아 있으면 Chrome을 완전히 종료한 뒤 다시 읽으세요.
- 열린 그룹·공유 그룹은 보호합니다. 닫힌 저장 그룹을 대상으로 합니다.
- 목록이 바뀌면 재조회가 필요합니다. 이름 대신 고유 식별자로 선택하고 해당 그룹과 탭만 수정합니다.
- 백업 저장·검증이 끝나기 전에 삭제하지 않습니다. 백업은 원래 기기의 해당 프로필·계정에 연결됩니다. 다른 계정으로 복원하지 않습니다.
- 쓰기 직후 전체 저장소를 예상 결과와 비교하여 무관한 레코드의 보존을 확인합니다. 알 수 없는 저장 형식은 수정하지 않습니다.

동기화 그룹을 삭제할 때는 Chrome 자체 동작과 같이 그룹의 삭제만 전파하고 연결 탭 레코드는 유지합니다. 그룹이 사라진 탭 레코드는 Chrome의 보관 정책에 따라 정리됩니다. 동기화 그룹의 복원은 이름·색상·탭 순서·주소를 유지한 새 그룹 생성으로 처리해 이전 임시 탭 기록과 분리합니다. 같은 백업을 중복 복원하지 않도록 확인합니다.

## 검증과 지원 범위

2026-12-14, **Windows 11 x64와 MacBook Air에서 Chrome 158.0.8127.108**을 사용해 실제 Google 계정의 양방향 삭제·복원 동기화를 검증했습니다. 자동 저장소 테스트는 양쪽에서 25개 시나리오를 통과했습니다. 상세 단계와 테스트 한계는 [검증 기록](docs/testing-2.1.md)에 있습니다. Chrome 내부 저장 형식이 바뀌면 앱 업데이트가 필요할 수 있습니다.

- Windows 10 1903 이상 / Windows 11 x64: .NET Framework 4.8과 Microsoft Edge WebView2 런타임을 사용합니다. 관리자 권한은 필요하지 않습니다.
- macOS 12 이상: Apple Silicon·Intel Universal 앱입니다. 실제 실행 검증은 Apple Silicon에서 했습니다. Intel 기기 실측은 하지 않았습니다. 현재 테스트판은 임시 서명만 있으며 Apple 개발자 서명·공증은 되어 있지 않습니다.

## 개발

```powershell
# Visual Studio C++ 도구, .NET SDK 8, Git 필요
powershell -NoProfile -ExecutionPolicy Bypass -File desktop/windows/build.ps1
```

```sh
# Xcode command-line tools, CMake >= 3.22, Git 필요
bash desktop/macos/build.sh
```

공통 C++ 엔진은 LevelDB·Snappy·JSON 의존성을 고정 커밋에서 가져와 앱에 포함합니다. 설치된 Node/Python 없이 앱을 실행합니다. 백업은 브라우저 전체를 덮어쓰지 않고 선택한 레코드를 복원합니다. 계정 토큰·쿠키·비밀번호는 읽지 않습니다.

```sh
node tools/generate-strings.mjs
node --check desktop/shared/ui/app.js
```

[엔진과 테스트](desktop/engine) · [실계정 재검증 절차](docs/testing-2.1.md) · [설계 조사](docs/clickless-batch-research.md) · [라이선스](desktop/THIRD-PARTY-NOTICES.md)

확장과 2.0 메뉴 자동화 버전은 종료했습니다. 이전 소스와 영상은 이력으로 보관하며 현재 앱의 동작 예시로 사용하지 않습니다.

MIT · Bonnate
