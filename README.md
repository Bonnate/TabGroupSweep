<div align="center">
<img src="desktop/shared/ui/icon.svg" width="72" alt="">

# Tab Group Sweep

**Chrome에 쌓인 저장 그룹을 골라 한 번에 정리하세요.**

[Windows 테스트판](https://github.com/Bonnate/TabGroupSweep/releases/download/v2.0.0-beta.2/TabGroupSweep-2.0.0-beta.2-Windows.exe) · [Mac 테스트판](https://github.com/Bonnate/TabGroupSweep/releases/download/v2.0.0-beta.1/TabGroupSweep-2.0.0-beta.1-macOS.zip) · [개인정보](PRIVACY.md)

</div>

| White | Black |
| --- | --- |
| ![화이트 화면. 예시 그룹](docs/native-light.png) | ![블랙 화면. 예시 그룹](docs/native-dark.png) |

Windows 실행 파일과 Mac 앱으로 배포합니다. Chrome 확장은 사용하지 않습니다. 확장 버전은 종료했으며 웹 스토어 심사를 취소했습니다. 이전 소스는 Git 이력에 남아 있습니다.

## 사용

1. Chrome의 일반 창 하나를 열어 두고 앱을 실행하세요.
2. **목록 조회**로 크롬에 저장된 그룹을 읽습니다. 이름 검색, ✅ 완료, ⌛ 대기, AI 필터로 대상을 좁힐 수 있습니다. 검색창 오른쪽에서 제외할 이름을 입력하세요.
3. **삭제 없이 점검**으로 크롬 메뉴에서 삭제 명령을 찾을 수 있는지 먼저 확인할 수 있습니다.
4. 정리할 항목을 선택하고 삭제를 확인하세요. 같은 이름의 항목은 수량을 함께 표시하며 묶어서 선택됩니다.

그룹 이름의 이모지를 그대로 표시합니다. Windows에서는 Segoe UI Emoji, Mac에서는 Apple Color Emoji를 사용해 해당 OS의 Chrome과 같은 글리프로 보입니다. 선택 체크박스는 그룹 이름 옆에 별도로 표시합니다. 상단에서 블랙·화이트와 한국어, English, 日本語, 简体中文, 繁體中文을 선택할 수 있습니다.

## 현재 테스트 범위

- **Windows 10/11 x64** — .NET Framework 4.8과 Microsoft Edge WebView2 런타임을 사용합니다. 이 PC에는 두 구성요소가 이미 설치되어 있습니다. 앱 파일에 WebView2 SDK와 화면 파일을 내장합니다. Chrome 한글·영문 메뉴 이름을 지원합니다. 실제 한글 Chrome에서 조회·비삭제 점검·샘플 그룹 삭제를 확인했습니다. `beta.2`에서는 현재 영어 Chrome의 `group - Closed` / `group - Opened` 표기와 도구 모음 대소문자 차이를 지원하며, 계정 없는 촬영 프로필에서 8개 조회 → 완료 그룹 6개 삭제 → 나머지 2개 보존을 확인했습니다.
- **macOS 12 이상, Apple Silicon·Intel** — 하나의 공용 앱입니다. WebKit은 macOS 내장 구성요소를 사용합니다. MacBook Air에서 두 CPU용 빌드와 두 테마의 실제 WebKit 렌더링을 확인했습니다. 크롬 메뉴 조작 검증은 **손쉬운 사용 권한 허용 전이므로 미완료**입니다. 이번 Mac 테스트판은 임시 서명만 있으며 Apple 개발자 서명·공증은 되어 있지 않습니다.
- Mac에서는 시스템 설정 → 개인정보 보호 및 보안 → 손쉬운 사용에서 앱을 허용해야 합니다. 앱의 **권한 설정**에서도 요청할 수 있습니다. Windows에서는 관리자 권한이 필요하지 않습니다.

## 동작과 주의점

앱이 Chrome의 실제 메뉴를 열고 목록을 확인한 다음 선택한 그룹을 삭제합니다. 실행 중에는 마우스와 키보드 조작을 잠시 멈춰 주세요. 다른 창에 포커스를 옮기거나 그룹 목록이 달라지면 처리를 중단합니다.

그룹 삭제는 다른 기기에 동기화될 수 있으며 복원 기능은 없습니다. Mac 목록에는 열린 저장 그룹도 포함될 수 있으므로 해당 그룹을 삭제하면 소속 탭도 닫힙니다. Windows 목록은 닫힌 그룹만 표시합니다. 공유 그룹은 삭제 명령을 확인할 수 없으면 중단합니다.

프로필 데이터베이스와 로그인 토큰은 읽거나 수정하지 않습니다. Windows의 자체 UI 캐시와 테마·언어 선택은 앱 전용 폴더에 보관합니다. Mac도 WebKit의 앱 전용 저장소를 사용합니다.

## 개발

- Windows — .NET SDK 8로 `dotnet build desktop/windows -c Release`를 실행합니다. 생성된 `TabGroupSweep.exe --self-test`는 이름 판독과 삭제 전 목록 검증을 점검합니다.
- Mac — `bash desktop/macos/build.sh`로 Universal 앱을 만듭니다. 빌드 머신에는 Xcode 명령행 도구가 필요합니다. 공개 배포 전 Apple 개발자 서명과 공증이 필요합니다.
- 화면 — `desktop/shared/ui`를 두 플랫폼이 공유합니다. `node --check desktop/shared/ui/app.js`로 문법을 검사합니다.
- [실제 화면 촬영·영어 영상 편집](tools/demo/README.md) — 샘플 프로필을 이용한 수동 삭제와 앱 일괄 삭제 비교입니다.
- [외부 코드 라이선스](desktop/THIRD-PARTY-NOTICES.md) · [확장 API 조사 이력](docs/closed-group-research.md)

MIT · Bonnate
