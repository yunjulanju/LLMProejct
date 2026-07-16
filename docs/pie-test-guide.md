# PIE 대화 시스템 테스트 매뉴얼

`ANpcCharacter` + `ULlmRelayClient` + `UNpcPersonaDataAsset`로 구성된 NPC 대화 시스템을
에디터(PIE)에서 실제로 돌려보는 절차입니다.

관련 문서: [`ue5-integration.md`](./ue5-integration.md) (relay 서버 API 스펙)

구성 요약:
- `UNpcPersonaDataAsset` — NPC 페르소나 데이터(NpcId / NpcName / SystemPrompt / Context)
- `ULlmRelayClient` — GameInstanceSubsystem. relay 서버 호출(`Chat`/`Reset`/`Health`), 기본 주소 `http://127.0.0.1:8000`
- `ANpcCharacter` — `Persona` 지정, `StartConversation()` 호출, 응답을 `OnNpcReplyReceived`(BP 이벤트)로 전달

---

## 0. 서버 먼저 켜기 (실행 순서 중요)

UE보다 서버를 먼저 띄우는 것을 권장합니다. **llama.cpp → relay → UE** 순서입니다.

### 1) llama.cpp server (포트 8080)

모델을 로드해 llama.cpp 서버를 띄웁니다. 기본적으로 relay는 `http://127.0.0.1:8080`을 봅니다.

```bash
# 예시 — 실제 실행 파일/모델 경로는 환경에 맞게 교체
llama-server -m <model>.gguf --host 127.0.0.1 --port 8080
```

확인:
```bash
curl http://127.0.0.1:8080/health
```

### 2) relay 서버 (포트 8000)

relay 서버는 이 저장소에 없습니다(별도 프로젝트). 해당 프로젝트의 실행 방법대로 띄우되,
필요 시 환경변수로 llama.cpp 주소 등을 지정합니다.

| 환경변수 | 기본값 | 설명 |
|----------|--------|------|
| `LLAMA_BASE_URL` | `http://127.0.0.1:8080` | llama.cpp 주소 |
| `MAX_HISTORY_TURNS` | `10` | 유지할 최대 대화 턴 |
| `REQUEST_TIMEOUT` | `30.0` | llama.cpp 요청 타임아웃(초) |

```bash
# 예시 — relay 프로젝트의 실제 실행 명령으로 교체
# (uvicorn 기반이라면 대략 아래 형태)
LLAMA_BASE_URL=http://127.0.0.1:8080 uvicorn main:app --host 127.0.0.1 --port 8000
```

### 3) 연결 확인 (가장 중요)

```bash
curl http://127.0.0.1:8000/health
# 기대: {"server": true, "llama": true}
```

- `server:false` → relay 서버가 안 떠 있음
- `llama:false` → relay는 떴지만 llama.cpp에 접근 못 함(포트/모델 확인)

두 값이 모두 `true`가 된 뒤 PIE로 넘어가세요.

---

## 1. 레벨에 NPC 배치 (DataAsset 연결)

### 1-1. 페르소나 DataAsset 만들기 (없다면)

Content Browser에서 우클릭 → **Miscellaneous → Data Asset** → 클래스로 **NpcPersonaDataAsset** 선택.
생성한 애셋을 열고 채웁니다.

| 필드 | 예시 | 비고 |
|------|------|------|
| `NpcId` | `bob` | relay `npc_id`. **응답 라우팅 키라 고유해야 함** (아래 주의 참고) |
| `NpcName` | `Bob` | 표시용 |
| `SystemPrompt` | `You are a gruff blacksmith.` | 페르소나 |
| `Context` | (비워도 됨) | 이번 상황 정보(선택) |

### 1-2. ANpcCharacter Blueprint 만들기 (권장)

`ANpcCharacter`는 C++ 클래스이고 메시/입력이 없습니다. 그리고 응답을 받는
`OnNpcReplyReceived`가 **BlueprintImplementableEvent**라, 확인하려면 BP 하위 클래스가 필요합니다.

1. Content Browser 우클릭 → **Blueprint Class** → 부모 클래스 검색에서 **NpcCharacter** 선택 → 이름 예: `BP_NpcBob`
2. (선택) `Mesh` 컴포넌트에 스켈레탈 메시를 지정하면 뷰포트에서 눈에 보입니다. 로직 테스트만이라면 없어도 동작합니다.
3. **Class Defaults** 또는 디테일 패널에서 **Persona** 프로퍼티에 1-1에서 만든 DataAsset을 지정.
4. `BP_NpcBob`를 레벨에 드래그해 배치.

> DataAsset을 BP의 Class Defaults에 넣으면 그 BP로 배치한 모든 인스턴스가 공유합니다.
> NPC마다 다른 페르소나를 주려면, 레벨에 배치한 **각 인스턴스의 디테일 패널**에서
> `Persona`를 개별 지정하세요(`EditAnywhere`라 인스턴스별 오버라이드 가능).

### 1-3. GameInstance 관련

`ULlmRelayClient`는 `UGameInstanceSubsystem`이라 **자동 생성**됩니다. 별도 GameInstance 설정이나
등록은 필요 없습니다. relay 주소를 바꾸려면 실행 중 `BaseUrl`(BlueprintReadWrite)을
`Chat` 호출 전에 설정하면 됩니다. 기본값은 `http://127.0.0.1:8000`.

---

## 2. 대화 트리거 (입력 바인딩이 아직 없을 때)

현재 `StartConversation(FString PlayerMessage)`는 `BlueprintCallable`이지만 어디서도 호출되지
않습니다. 테스트용으로 호출하는 3가지 방법을 난이도순으로 제시합니다.

### 방법 A — 원샷 스모크 테스트 (가장 간단)

`BP_NpcBob`의 이벤트 그래프에서:

```
Event BeginPlay ─► Delay (1.0s) ─► StartConversation (Player Message = "Hello")
```

PIE 시작 1초 뒤 자동으로 한 턴 대화가 발생합니다. 연결/응답이 되는지 확인하는 용도입니다.

### 방법 B — 키 입력으로 반복 트리거 (권장)

1. 레벨에서 배치한 NPC 액터를 선택.
2. **Level Blueprint** 열기(툴바 Blueprints → Open Level Blueprint).
3. 그래프에서 우클릭 → **"Create a Reference to <선택한 NPC>"** 로 참조 노드 생성.
4. 키 이벤트 추가: 우클릭 → 예 **Keyboard Event → E**.
5. 연결:

```
Keyboard E (Pressed) ─► StartConversation (Target = NPC 참조, Player Message = "안녕?")
```

PIE 중 `E`를 누를 때마다 대화가 발생합니다. (Level Blueprint의 키 이벤트는 PIE에서 기본적으로
입력을 받습니다. 만약 안 먹으면 뷰포트를 한 번 클릭해 포커스를 주세요.)

> 프로젝트에 Enhanced Input이 이미 있으므로 나중에 정식으로는 InputAction을 만들어
> Pawn에서 바인딩하는 방식으로 넘어가면 됩니다. 지금은 위 두 방법으로 충분합니다.

### 방법 C — 응답 표시까지 확인

`BP_NpcBob`에서 `OnNpcReplyReceived` 이벤트를 구현합니다(이벤트 그래프에서 우클릭 →
**Add Event → On Npc Reply Received**, 또는 My Blueprint 패널의 오버라이드 목록).

```
On Npc Reply Received (Reply Text) ─► Print String (In String = Reply Text)
```

가장 빠른 확인은 **Print String**입니다. 실제 위젯 표시는 여기서 UMG 위젯에 텍스트를
넣는 식으로 확장하면 됩니다.

---

## 3. 정상 동작 시 결과 확인 위치

| 무엇 | 어디서 | 내용 |
|------|--------|------|
| NPC 응답 성공 | `OnNpcReplyReceived` (BP) | `bOk==true`일 때 호출. Print String / 위젯으로 확인 |
| 화면 출력 | PIE 뷰포트 좌상단 | 방법 C의 Print String 결과 |
| 대화 실패 | **Output Log** (Window → Output Log) | `LogTemp: Warning:` 로 아래 코드별 메시지 |

실패 시 Output Log 메시지(전부 `[ANpcCharacter] <NpcId>:` 접두):
- `llm_timeout` → `llama.cpp 응답 시간 초과`
- `llm_unavailable` → `llama.cpp 연결 실패/비정상 응답`
- 그 외(`request_failed` 등) → `대화 실패 (error=...)` — **relay 서버 자체에 도달 못 함**(서버 꺼짐/주소 오류)일 가능성이 큼

추가 확인 지점:
- **relay 서버 콘솔** — `/chat` 요청이 들어오는지, turn_count 증가 등
- **llama.cpp 콘솔** — 실제 추론이 도는지
- Output Log에서 `LogHttp` 카테고리 — HTTP 요청 상세

---

## 4. 빠른 점검 체크리스트

1. `curl http://127.0.0.1:8000/health` → `{"server":true,"llama":true}` 확인
2. NPC 인스턴스의 `Persona`가 비어있지 않은지 (비면 Output Log에 "Persona가 지정되지 않아..." 경고)
3. `NpcId`가 채워져 있는지 — **비어 있으면 응답 필터를 통과 못 해 `OnNpcReplyReceived`가 안 불림**
4. 방법 C의 `OnNpcReplyReceived` 구현이 실제로 연결됐는지

---

## 주의: NpcId와 응답 라우팅

`OnChatResponse`는 서브시스템에 **하나뿐인** 델리게이트이고, 배치된 모든 `ANpcCharacter`가
여기에 바인딩됩니다. 각 NPC는 응답의 `npc_id`가 자기 `Persona->NpcId`와 **일치할 때만** 처리합니다.

따라서:
- 서로 다른 NPC는 **서로 다른 `NpcId`** 를 가져야 합니다(같으면 둘 다 같은 응답을 처리).
- `NpcId`가 비어 있으면 응답이 매칭되지 않아 `OnNpcReplyReceived`가 호출되지 않습니다.
