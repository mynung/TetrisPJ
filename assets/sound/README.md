# 효과음 폴더

게임은 실행할 때 이 폴더(`assets/sound/`)에서 아래 WAV 파일을 찾습니다.
파일이 없으면 그 소리만 나지 않고 게임은 그대로 진행됩니다. (Windows에서만 재생)

| 파일 | 언제 |
| --- | --- |
| select.wav | 메뉴 이동, Enter |
| lock.wav | 박스가 고정될 때 |
| clear.wav | 줄 삭제(출고) |
| break.wav | 파손주의 박스 파손 |
| bonus.wav | 안전 적재, 냉동 묶음 보너스 |
| stage_clear.wav | 근무일 완료 |
| stage_fail.wav | 적재 실패, 시간 초과 |
| speedup.wav | 컨베이어 가속 |
| supervisor.wav | 반장 순찰 예고 |
| tick.wav | 남은 시간 10초 이하 매초 |
| dialog.wav | 대사 넘길 때 |
| ending.wav | 엔딩 제목 표시 |

- 12개 모두 `tools/make_sounds.py`로 팀이 직접 합성한 소리입니다 (외부 음원 없음 → 저작권 문제 없음).
  소리를 바꾸려면 스크립트의 음 높이·길이를 고친 뒤 `python3 tools/make_sounds.py`를 다시 실행합니다.
- 설정 화면에서 효과음을 끌 수 있습니다.
- Visual Studio에서 디버그 실행하면 작업 폴더가 프로젝트 폴더라서 이 경로를 그대로 찾습니다.
  exe를 직접 실행할 때는 exe 옆에 `assets/sound/` 폴더를 함께 두세요.
