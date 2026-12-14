# 개인정보 처리 안내

Tab Group Sweep은 Windows와 macOS에서 Chrome의 기본 저장 그룹 메뉴를 읽고 선택한 그룹을 삭제하는 로컬 앱입니다.

- 그룹 이름과 수량은 앱 실행 중 메모리에서 처리합니다. 분석·광고·외부 전송을 하지 않습니다.
- Chrome의 프로필 데이터베이스, 계정 토큰, 쿠키와 비밀번호 파일에는 접근하지 않습니다.
- Windows는 UI Automation으로 Chrome의 네이티브 메뉴를 조작합니다. Mac은 사용자가 허용한 손쉬운 사용 권한으로 해당 메뉴를 조작합니다.
- 언어와 테마 선택은 앱의 로컬 웹 화면 저장소에 보관합니다. Windows의 화면 파일, WebView2 로더와 화면 캐시는 `%LOCALAPPDATA%/Bonnate/TabGroupSweep` 아래에 생성합니다.
- 앱에서 시작한 삭제가 Chrome 동기화로 다른 기기에 반영될 수 있습니다.

문의는 [GitHub Issues](https://github.com/Bonnate/TabGroupSweep/issues)로 받습니다. 공개 글에 개인 그룹 이름이나 주소를 포함하지 마세요.
