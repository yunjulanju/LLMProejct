# NPC와 대화하기 — 입력 사용법

"NPC에게 어떻게 메시지를 입력하냐"에 대한 안내입니다.

## 먼저 알아둘 것

지금 대화의 진입점은 이 함수 하나입니다:

```
ANpcCharacter::StartConversation(FString PlayerMessage)   // BlueprintCallable
```

즉 **"PlayerMessage 문자열을 이 함수에 넘기면"** NPC가 relay 서버로 그 메시지를 보내고,
응답이 오면 `OnNpcReplyReceived(ReplyText)` 이벤트가 호출됩니다.

**중요:** 플레이어가 게임 화면에서 직접 글자를 타이핑하는 입력창은 아직 없습니다.
그래서 방법이 두 가지입니다.

- 서버 실행/NPC 배치가 아직이라면 먼저 [`pie-test-guide.md`](./pie-test-guide.md)를 보세요.

---

## 방법 1. 타이핑 없이 바로 대화하기 (고정 메시지)

미리 정해둔 문자열을 키 입력으로 전송합니다. 가장 빠릅니다.

1. 레벨에 배치한 NPC 액터 선택.
2. 툴바 **Blueprints → Open Level Blueprint**.
3. 그래프 우클릭 → **Create a Reference to <선택한 NPC>** 로 참조 노드 생성.
4. 우클릭 → **Keyboard Event → E** 추가.
5. 연결:

```
Keyboard E (Pressed) ─► StartConversation
                          Target        = (NPC 참조)
                          Player Message = "안녕, 넌 누구야?"
```

PIE 실행 후 `E`를 누르면 그 고정 문장으로 대화가 발생합니다.
문장을 바꾸려면 `Player Message` 핀의 텍스트를 수정하면 됩니다.

> 여러 문장을 시험하려면 키를 여러 개 만들어(1, 2, 3 …) 각기 다른 `Player Message`를
> 연결해두면 됩니다.

---

## 방법 2. 실제로 타이핑해서 대화하기 (입력창 만들기)

플레이어가 화면에서 글자를 쳐서 보내려면 UMG 입력창을 하나 만들어야 합니다.
아직 없는 위젯이라 아래 순서로 새로 만듭니다.

입력·전송·응답 표시 로직은 이미 C++ `UChatInputWidget`에 구현돼 있습니다.
따라서 에디터에서는 **이 클래스의 자식 WBP를 만들고 위젯 두 개를 정해진 이름으로 배치**하기만 하면 됩니다.

### 2-1. WBP_ChatInput 만들기 (ChatInputWidget 자식)

1. Content Browser 우클릭 → **User Interface → Widget Blueprint**.
2. 부모 클래스 선택 창에서 **ChatInputWidget** 을 검색해 선택 → 이름 `WBP_ChatInput`.
   (부모 선택 창이 안 뜨면, 만든 뒤 **File → Reparent Blueprint → ChatInputWidget**)

### 2-2. 위젯 두 개 배치 (이름 정확히)

디자이너에서 아래 두 위젯을 배치하고 이름을 **정확히** 맞춥니다. 이름이 C++의
`BindWidget` 대상과 일치해야 하며, 틀리면 컴파일 시 바인딩 에러가 납니다.

| 배치할 위젯 | 이름(필수) | 용도 |
|-------------|-----------|------|
| Editable Text Box | `MessageInput` | 플레이어 입력 |
| Text Block | `ReplyText` | NPC 응답 표시 |

전송/초기화/응답표시는 C++가 처리하므로 **이벤트 그래프에 노드를 연결할 필요가 없습니다.**
동작 요약:
- `MessageInput`에서 **Enter**로 커밋 → `TargetNpc->StartConversation(입력텍스트)` 호출 후 입력창 비움
- NPC 응답(`OnReply`) 수신 → `ReplyText`에 응답 표시

> `TargetNpc`는 C++ 변수이며 **Expose on Spawn** 이라 아래 Create Widget 노드에서 핀으로 지정합니다.

### 2-3. 화면에 띄우고 입력 모드 잡기

PIE에서 위젯에 타이핑하려면 화면에 올리고 입력 포커스를 UI로 줘야 합니다.
Level Blueprint(또는 Player Controller/Pawn의 BeginPlay)에서:

```
Event BeginPlay
  ─► Create Widget (Class = WBP_ChatInput, TargetNpc = 배치한 NPC 참조)  → [Widget]
  ─► [Widget] Add to Viewport
  ─► Set Input Mode Game And UI  (In Widget To Focus = MessageInput 이면 더 편함)
  ─► Show Mouse Cursor = true    (Player Controller에서)
```

이제 PIE에서 입력창을 클릭하고 글자를 친 뒤 **Enter**를 누르면 그 텍스트가
`StartConversation`으로 전달됩니다.

> 입력창을 클릭해도 글자가 안 쳐지면 대부분 **입력 모드/포커스** 문제입니다.
> `Set Input Mode Game And UI` + `Show Mouse Cursor`를 확인하고, 필요하면 위젯의
> `MessageInput`에 **Set Keyboard Focus** 를 호출하세요.

---

## 응답은 어디서 보나

성공하면 NPC의 `OnNpcReplyReceived(ReplyText)` 이벤트가 호출됩니다.
가장 빠른 확인은 NPC Blueprint에서:

```
On Npc Reply Received (Reply Text) ─► Print String (Reply Text)
```

- 화면 좌상단(Print String) 또는 **Output Log** 에서 응답 확인.
- 실패 시(서버 꺼짐, 타임아웃 등)에는 Output Log에 `LogTemp: Warning [ANpcCharacter] ...`
  경고가 뜹니다. 코드별 의미는 [`pie-test-guide.md`](./pie-test-guide.md) 3장 참고.

방법 2에서 응답 텍스트를 입력창 위젯에 같이 보여주고 싶다면, `OnNpcReplyReceived`에서
위젯의 Text Block에 `Set Text (Reply Text)` 하는 식으로 확장하면 됩니다.

---

## 전체 흐름 한눈에

```
[플레이어 입력]
  방법1: 키 입력(고정 문자열)
  방법2: 입력창에 타이핑 + Enter
        │
        ▼
ANpcCharacter::StartConversation(PlayerMessage)
        │  Persona(SystemPrompt/Context) + PlayerMessage
        ▼
ULlmRelayClient::Chat  ──(HTTP)──►  relay 서버  ──►  llama.cpp
        │
        ▼  (응답)
OnNpcReplyReceived(ReplyText)  ──►  Print String / 위젯 표시
```
