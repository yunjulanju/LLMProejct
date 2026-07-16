# 프로젝트 현황 (NPC 대화 시스템)

최종 업데이트: 2026-07-16

UE5.7 프로젝트에서 NPC가 relay 서버를 거쳐 llama.cpp와 대화하는 시스템을 구축 중입니다.
서버 API 스펙은 [`ue5-integration.md`](./ue5-integration.md) 참고.

## 아키텍처 한눈에

```
플레이어 입력 → ANpcCharacter::StartConversation
             → ULlmRelayClient::Chat ──HTTP──► relay(:8000) ──► llama.cpp(:8080)
             ◄── 응답(ok/reply/error) ──
HandleChatResponse (NpcId 필터)
   ├─ 성공: OnNpcReplyReceived(BIE) + OnReply(Dispatcher) → 위젯 ReplyText 표시
   └─ 실패: UE_LOG 경고 (llm_timeout / llm_unavailable / request_failed)
```

## 구현 완료 (C++)

프로젝트가 원래 Blueprint 전용이었고, 이번 작업으로 **C++ 모듈을 스캐폴딩**해 전환했습니다.

| 클래스 / 파일 | 부모 | 역할 |
|---------------|------|------|
| `UNpcPersonaDataAsset` | `UPrimaryDataAsset` | NPC 페르소나 데이터. 필드 `NpcId`/`NpcName`/`SystemPrompt`(멀티라인)/`Context`(멀티라인). 에디터에서 인스턴스 생성 |
| `ULlmRelayClient` | `UGameInstanceSubsystem` | `Chat`/`Reset`/`Health` 3개 함수(FHttpModule), 응답 델리게이트 3개. JSON은 `FJsonObject`. 성공은 `ok` 필드로 판단. `BaseUrl` 기본 `http://127.0.0.1:8000` |
| `ANpcCharacter` | `ACharacter` | `Persona` 지정, `StartConversation()`. `BeginPlay`에서 `OnChatResponse` 바인딩(`EndPlay` 해제). 응답을 NpcId로 필터. 성공 시 `OnNpcReplyReceived`(BIE) + `OnReply`(Dispatcher) 브로드캐스트, 실패 시 에러코드별 `UE_LOG` |
| `UChatInputWidget` | `UUserWidget` | 대화 입력 위젯 베이스. `MessageInput`(BindWidget), `ReplyText`(BindWidget), `TargetNpc`(ExposeOnSpawn). Enter 커밋 시 `StartConversation` 호출·입력창 초기화, `OnReply` 수신 시 `ReplyText` 표시 |

**모듈/빌드**
- `Source/LLMProejct/` 게임 모듈 + `.Target.cs` 2개, `.uproject`에 `Modules` 등록
- `Build.cs` 의존성: `Core/CoreUObject/Engine/InputCore/EnhancedInput/UMG` (Public), `HTTP/Json/Slate/SlateCore` (Private)

## 문서

- [`ue5-integration.md`](./ue5-integration.md) — relay 서버 API 스펙 (기존)
- [`pie-test-guide.md`](./pie-test-guide.md) — PIE 테스트 절차(서버 실행 순서, NPC 배치, 결과 확인)
- [`npc-chat-usage.md`](./npc-chat-usage.md) — 대화 입력 사용법(고정 메시지 / 타이핑 입력창)

## 남은 작업 / 유의사항

- [ ] **`WBP_ChatInput` 위젯 애셋 생성** — `ChatInputWidget`의 자식으로, `MessageInput`(Editable Text) / `ReplyText`(Text Block) 배치. 바이너리 애셋이라 에디터에서 직접 생성 필요. (절차: `npc-chat-usage.md` 방법 2)
- [ ] **PIE 엔드투엔드 테스트 미완료** — 서버 연동 실제 동작은 아직 검증 전.
- [ ] `player_id`는 임시 고정값 `"player_local"`. 플레이어 식별 체계 생기면 교체.
- [ ] 최신 변경(UMG 의존성, 위젯 클래스 추가) 이후 **프로젝트 파일 재생성 + 리빌드** 필요.

## 설계 메모

- `ULlmRelayClient.OnChatResponse`는 서브시스템에 하나뿐이라 모든 NPC가 공유 → **NPC별 `NpcId`가 고유해야** 하고, 응답은 NpcId로 필터링해 처리한다.
- `OnNpcReplyReceived`는 `BlueprintImplementableEvent`(외부 바인딩 불가)라, 위젯이 응답을 받도록 `ANpcCharacter`에 `OnReply`(BlueprintAssignable) Dispatcher를 별도로 추가했다.
- HTTP 완료 콜백은 `TWeakObjectPtr` 가드 / 위젯·액터는 `EndPlay`·`NativeDestruct`에서 언바인딩해 스테일 콜백을 방지한다.
