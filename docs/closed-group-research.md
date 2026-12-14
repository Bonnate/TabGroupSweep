# 닫힌 저장 그룹 삭제 구현 조사

확장 버전의 조사 이력이다. 2.0.0부터는 Windows·Mac 앱으로 전환했으며 Chrome 확장 배포는 종료했다.

2026-12-14에 확인했다. 목표는 Windows와 macOS의 일반 Chrome에서 **보조 프로그램 없이 확장만으로 브라우저 원래의 닫힌 저장 그룹을 삭제**하는 것이다. 확장 내부의 복사본 삭제, 단순 화면 숨김, 열린 그룹 해제는 이 목표의 달성으로 계산하지 않았다.

확인한 열 가지 제품·프로젝트 중 이 조건을 만족하는 구현은 찾지 못했다. 제품 설명에 쓰인 “saved groups”가 어느 저장소를 뜻하는지 실제 함수까지 대조했다. 다운로드한 패키지와 외부 소스는 분석만 했으며 설치·실행하지 않았다. 사용자의 Chrome 프로필 파일을 읽거나 수정하지 않았다.

| 제품 또는 프로젝트 | 확인한 구현 | 원래의 닫힌 저장 그룹 삭제 |
| --- | --- | --- |
| [Tab Sorter 1.0](https://chromewebstore.google.com/detail/tab-sorter/lllggpnplggilobkcagednmjckofnpbj) | 공식 배포 패키지의 `background.js`에서 `ungroupAllTabs()`를 확인했다. 현재 창의 `tabGroups.query()` 결과에 `tabs.ungroup()`을 호출한다. | 해당 기능 없음. 열린 그룹만 대상이다. |
| [Tab Groups Extension 1.0.10](https://chromewebstore.google.com/detail/tab-groups-extension/nplimhmoanghlebhdiboeellhgmgommi) | 공식 패키지의 `js/group-store.js`에서 `GroupStore.delete()`와 `deleteAll()`을 확인했다. 각각 `chrome.storage.local.remove()`와 `clear()`를 호출한다. 그룹은 앞서 `saveGroup()`으로 자체 저장소에 복사한다. | 자체 스냅샷만 삭제한다. 브라우저 저장 그룹을 지우는 구현은 아니다. |
| [Tab Sweep](https://github.com/spragginsdesigns/tab-sweep/blob/f32ef739207944775423e5d0d652682d6801c875/extension/review.js) | `scan()`이 `chrome.runtime.connectNative('com.tabsweep.helper')`로 목록과 삭제를 맡긴다. Windows C# 및 macOS Swift 프로그램이 따로 있다. | 지원하지만 별도 보조 프로그램이 필요하다. |
| [Tab Group Nuker](https://github.com/yguooo/tab-group-nuker/blob/97829587a14c4fac8ca98c17d5f66811f425c8be/extension/background.js) | `nukeOpenGroups()`는 `tabGroups.query()`와 `tabs.ungroup()`을 사용한다. 닫힌 그룹은 별도 macOS 종료 스크립트에서 처리한다. | 확장 부분에서는 지원하지 않는다. |
| [Claude Tab Group Cleaner](https://github.com/caffodian/claude-tab-group-cleaner/blob/e1ab34ea2863564f0fcb625c27389111bab0c1b7/lib/cleanup.js) | 정리 함수가 조회된 그룹의 소속 탭 ID에 `tabs.remove()`를 호출한다. | 열린 그룹을 처리하며, 닫힌 저장 그룹 조회·삭제 함수는 없다. |
| [MCP Group Cleanup](https://github.com/mattyopon/mcp-group-cleanup/blob/38040273502687ee131c05f5e3996053d9e821b8/cleanup-logic.js) | `performCleanupCore()`는 열린 그룹을 조회하고, `tabs.ungroup()` 후 `tabs.remove()`를 호출한다. | 열린 그룹이 저장 잔여물로 남는 것을 줄인다. 이미 닫힌 그룹은 처리하지 못한다. |
| [Tab Group Cleaner](https://github.com/tonidevmuay/tab-group-cleaner/blob/f412734ae1df39274c2f9d51ce5aa43478308dd1/tools/README.md) | 팝업은 열린 그룹을 해제 후 닫는다. 닫힌 그룹을 위해 별도 Node.js 도구로 프로필의 LevelDB를 수정한다. | 외부 도구가 있어야 처리한다. |
| [TabGroup Master](https://github.com/huseyincancalti/TabGroup-Master/blob/75a11a5db0d8371fa2fef2f5121b9646d74aa1fa/background.js) | `lib/chrome_import.js`에는 순수 JS 파일 가져오기가 있다. 그러나 `deleteGroup()`은 `store.savedGroups`를 갱신하고 재가져오기 방지 기록을 저장한다. 소스의 `DELETED_KEYS` 설명에도 Chrome 동기화 DB에는 원본이 남는다고 명시되어 있다. | 파일 가져오기와 확장 내부 목록 삭제까지만 가능하다. 원본 삭제는 아니다. |
| [chrome-tab-group-cleaner](https://github.com/franzenzenhofer/chrome-tab-group-cleaner/blob/756969de087f7b235b74204e737a8b990bd30484/src/store.ts) | Node.js `classic-level`로 프로필 DB를 열어 기록을 수정한다. 쓰기에는 실행 중인 Chrome의 DB 잠금을 우회하지 않는다. | 확장 밖에서 Chrome 종료 후 처리한다. |
| [chrome-tabgroup-cleaner](https://github.com/tristanbethe/chrome-tabgroup-cleaner/blob/46409f770fd7dc93de164629498c7100d4f06489/python-tools/clean_saved_tab_groups_v1.py) | Python으로 프로필 LevelDB의 저장 그룹 레코드를 찾아 삭제 기록을 추가한다. | 확장 밖에서 Chrome 종료 후 처리한다. |

직접 분석한 공식 패키지는 다음 식별자로 재확인할 수 있다. 패키지 원문은 이 저장소에 재배포하지 않았다.

| Chrome 웹 스토어 ID | 버전 | 내려받은 CRX의 SHA-256 |
| --- | --- | --- |
| `lllggpnplggilobkcagednmjckofnpbj` | 1.0 | `67caf878f99ed8e5bb98da5fbe47f0d07817de10868882dac249d842622fdc4e` |
| `nplimhmoanghlebhdiboeellhgmgommi` | 1.0.10 | `30e44bbaba7752ab8a6812634390318cb6752eacfc4f4415adc26940aa898e0f` |

확장 API 외에 검토한 접근도 삭제 경로로 이어지지 않았다.

| 접근 | 크롬 구현에서 확인한 제약 |
| --- | --- |
| 최근 닫은 세션에서 그룹을 찾기 | [`sessions_api.cc`](https://github.com/chromium/chromium/blob/main/chrome/browser/extensions/api/sessions/sessions_api.cc)의 `SessionsGetRecentlyClosedFunction::Run()`은 닫힌 그룹을 개별 탭으로 나누어 반환한다. 그룹 지원은 미구현 항목으로 남아 있다. 모든 저장 그룹을 나열하거나 삭제하는 API가 아니다. |
| 디버거로 크롬 저장 그룹 메뉴 클릭 | [`debugger_api.cc`](https://github.com/chromium/chromium/blob/main/chrome/browser/extensions/api/debugger/debugger_api.cc)의 `MayAttachToURL()`은 WebUI 연결을 거부한다. 일반 확장은 브라우저 전체 디버깅 대상으로 연결할 수 없다. [`input_handler.cc`](https://github.com/chromium/chromium/blob/main/content/browser/devtools/protocol/input_handler.cc)는 허용되지 않은 입력을 브라우저 UI에 전달하지 않는다. 일반 웹페이지 조작 권한으로 메뉴 자동 삭제를 구현할 근거가 없다. |
| 접근성 트리로 네이티브 메뉴 클릭 | [`_manifest_features.json`](https://github.com/chromium/chromium/blob/main/extensions/common/api/_manifest_features.json)의 `automation`은 승인된 확장 ID에만 제공하는 비공개 기능이다. 일반 배포 확장에 적용할 수 없다. |
| 사용자가 폴더를 지정하고 JS로 원본 DB 수정 | [`chrome_file_system_access_permission_context.cc`](https://github.com/chromium/chromium/blob/main/chrome/browser/file_system_access/chrome_file_system_access_permission_context.cc)의 차단 목록에 `chrome::DIR_USER_DATA`와 모든 하위 경로가 있다. 복사본을 가져오는 기능은 가능하지만 원본 삭제를 대체하지 못한다. |

처음 추천했던 Tab Sorter와 Tab Groups Extension은 원래 요청한 닫힌 그룹 삭제에 적합한 대안으로 확인되지 않았다. 현재 Tab Group Sweep도 열린 그룹만 정리하므로 그 요청은 미해결이다. 이번 조사는 문서만 추가하며, 삭제 기능이 생긴 것처럼 새 버전을 배포하지 않는다.
