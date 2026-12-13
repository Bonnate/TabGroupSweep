<div align="center">

<img src="extension/128.png" width="76" alt="">

# Tab Group Sweep

**Keep the tabs. Clear the groups.**  
탭은 열어 두고, 작업을 마친 그룹만 한 번에 정리하세요.

[![Release](https://img.shields.io/github/v/release/Bonnate/TabGroupSweep?color=181818)](https://github.com/Bonnate/TabGroupSweep/releases/latest)
[![Tests](https://github.com/Bonnate/TabGroupSweep/actions/workflows/tests.yml/badge.svg)](https://github.com/Bonnate/TabGroupSweep/actions)
![Chrome](https://img.shields.io/badge/Chrome-137%2B-444444)
[![MIT](https://img.shields.io/badge/license-MIT-555555)](LICENSE)

[다운로드](https://github.com/Bonnate/TabGroupSweep/releases/latest) · [개인정보](PRIVACY.md) · [제안과 오류 신고](https://github.com/Bonnate/TabGroupSweep/issues)

![블랙 테마와 체크 표시 필터 예시](docs/black.png)

</div>

## 빠른 시작

1. 최신 릴리스에서 **TabGroupSweep** ZIP을 받아 고정된 폴더에 압축을 풉니다.
2. Chrome에서 `chrome://extensions`를 열고 **개발자 모드 → 압축해제된 확장 프로그램을 로드합니다**를 누릅니다. manifest.json이 있는 폴더를 선택하세요.
3. 확장 아이콘을 누르고 필터를 고릅니다. **전체 선택** 후 남길 그룹을 체크 해제합니다.
4. 그룹과 탭 수를 확인하고 해제를 확정합니다. 완료 안내가 나올 때까지 팝업을 유지하세요.

> [!IMPORTANT]
> 북마크 바에 이름이 보여도 그룹이 닫혀 있으면 검색되지 않습니다. 그룹 이름을 클릭해 연 다음 확장 아이콘을 다시 누르세요. 공유 그룹은 제외됩니다. 그룹 구성은 복원할 수 없으며 변경이 다른 기기에 동기화될 수 있습니다.

## 화면과 언어

상단 언어 메뉴에서 한국어, English, 日本語, 简体中文, 繁體中文을 고를 수 있습니다. **Auto**는 Chrome 언어를 따르고 지원하지 않는 언어는 영어로 표시합니다. 아래쪽에서 블랙·화이트 모드를 전환하세요. 두 설정만 이 기기에 저장됩니다.

**✅ 완료**는 그룹 색상과 관계없이 이름 어디에나 있는 ✅, ☑, ✔, ✓를 찾습니다. 검색창 오른쪽에서 상세 필터를 열면 창, 색상, 제외할 이름과 추가 템플릿을 선택할 수 있습니다.

## 상황별 필터

| 정리할 대상 | 빠른 필터 | 함께 쓰면 좋은 조건 |
| --- | --- | --- |
| AI 작업 후보 | AI · ✅ · ⏳ | 제외할 이름에 개인, 보관 입력 |
| 끝난 작업 | ✅ 완료 | 현재 창 |
| 대기 중인 작업 | ⏳ 대기 | ⌛와 ⏳ 모두 인식 |
| 이름이 겹치는 작업 | 같은 이름 | 남길 그룹 하나는 직접 체크 해제 |
| 탭 하나만 남은 그룹 | 탭 1개 | 그룹 색상 |
| 제목 없는 그룹 | 이름 없음 | 현재 창 |

AI 필터는 이름이 AI이거나 이름에 완료·대기 기호가 있는 그룹을 찾습니다. 실제 생성자는 확인하지 않습니다. 쉼표로 여러 단어를 입력하면 하나라도 포함된 이름을 찾고, 제외 조건을 우선합니다. 필터를 바꾸면 기존 선택이 풀립니다.

## Development

Load the **extension** directory unpacked in Chrome 137+. No build step or dependencies. Only the tabGroups permission is requested. Closed saved groups must be opened first.

- Run **node --test** with Node.js 24 to check filtering and mocked Chrome API behavior.
- Run **node docs/demo.mjs** and open http://127.0.0.1:18376/ for an interactive preview with sample groups. No live tabs are changed.
- Package only the contents of **extension/** with manifest.json at the ZIP root.

[MIT](LICENSE) · Bonnate
