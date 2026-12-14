# 개인정보 처리 안내

Tab Group Sweep 2.1은 Windows와 macOS에서 Chrome을 종료한 뒤 저장 그룹 데이터베이스를 읽고 선택한 그룹을 일괄 삭제·복원하는 로컬 앱입니다.

- 프로필 목록은 Chrome의 Local State에서 읽습니다. 저장 그룹 이름·탭 주소·동기화 메타데이터는 선택한 프로필의 Sync Data/LevelDB에서 읽습니다. 변경 시 선택한 그룹과 연결된 레코드만 처리하며, 다른 동기화 레코드는 보존합니다. 동기화 그룹의 탭 레코드는 Chrome 자체 삭제 동작과 같이 그룹에서 분리된 상태로 보관되며 Chrome의 보관 정책에 따라 정리될 수 있습니다.
- 삭제 전에 선택한 레코드의 백업을 로컬에 저장합니다. 백업에는 해당 그룹 이름, 탭 주소·제목과 동기화 메타데이터가 들어 있습니다. 백업은 암호화하지 않으므로 OS 계정과 디스크의 접근 제어를 따릅니다. 앱에서 백업을 자동 전송하지 않습니다.
- 쿠키·비밀번호·인증 토큰 저장소에 접근하지 않습니다. 백업의 프로필·계정 연결 정보는 해시로 저장합니다. 분석·광고 기능과 앱 자체 네트워크 전송은 없습니다.
- 마우스·키보드 입력 자동화와 손쉬운 사용 권한을 사용하지 않습니다. 크롬에 정상 종료를 요청하고, 종료나 독점 저장소 잠금을 확인하지 못하면 변경을 중단합니다.
- 언어와 테마 선택은 앱의 로컬 웹 화면 저장소에 보관합니다. Windows의 화면 파일, WebView2 로더와 화면 캐시는 `%LOCALAPPDATA%/Bonnate/TabGroupSweep` 아래에 생성합니다.
- 백업 위치는 Windows의 `%LOCALAPPDATA%/Bonnate/TabGroupSweep/Backups`, macOS의 `~/Library/Application Support/Bonnate/TabGroupSweep/Backups`입니다. 백업은 기기 간 자동 공유하지 않습니다.
- Chrome을 다시 실행하면 Chrome 자체 동기화가 그룹 삭제·복원을 다른 기기에 반영할 수 있습니다. 앱은 Google 로그인 정보나 동기화 서버에 직접 접근하지 않습니다.

문의는 [GitHub Issues](https://github.com/Bonnate/TabGroupSweep/issues)로 받습니다. 공개 글에 개인 그룹 이름이나 주소를 포함하지 마세요.
