# CoreKit Test Guide (테스트 작성 및 관리 가이드)

본 문서는 새로운 개발 요구가 생기거나 코어 프레임워크가 수정되었을 때, `Verification` 스위트(Suite)에 새로운 테스트를 **추가**하거나 **수정/삭제**하는 방법을 설명합니다.

---

## 1. 테스트 추가 방법

새로운 테스트 코드를 작성할 때는 `Verification` 폴더 내부의 적절한 `.cpp` 파일을 선택하거나, 신규 모듈인 경우 새 파일을 만듭니다.

### A. 기존 파일에 추가할 때

테스트 그룹(Test Suite)의 이름과, 테스트 단위(Test Name) 목적의 함수명으로 `TEST(그룹명, 이름)` 매크로 블록을 하나 정의합니다.

```cpp
// 예: StringUtilTest.cpp 파일 내부
TEST(StringUtilTest, SplitTest) {
    std::string text = "Core,Kit,Test";
    auto parts = StringUtil::Split(text, ',');
    ASSERT_EQ(parts.size(), 3u);
    EXPECT_STREQ(parts[0].c_str(), "Core");
}
```

### B. 신규 모듈 테스트 파일 생성 시

만약 `DatabaseKit` 모듈이 생겨 `DatabaseTest.cpp` 파일을 만들고 싶다면:

1. `Verification/DatabaseTest.cpp` 파일을 생성합니다.
2. `Verification/CMakeLists.txt` 파일을 열고 파라미터 리스트에 추가합니다.
   ```cmake
   add_executable(CoreKitVerification
       # ... 기존 파일들 ...
       DatabaseTest.cpp   # <- 여기에 새 파일명 추가
   )
   ```

---

## 2. 테스트 수정 / 삭제

- 코드를 삭제하려면, 조건부 검사 라인(EXPECT)을 지우거나 `TEST` 블록 단위 전체를 지우면 됩니다.
- 완전히 테스트 파일 빌드에서 제외하고 싶다면 `Verification/CMakeLists.txt` 목록에서 제거합니다.

> [!TIP]
> 일부 테스트를 잠깐 동안만 실행시키고 싶지 않을 때는 굳이 지울 필요 없이 `TEST`의 두 번째 이름을 `DISABLED_이름` 으로 변경하면 프레임워크에서 실행을 무시합니다.
> ```cpp
> TEST(NetworkTest, DISABLED_PerformanceDDoS)
> ```

---

## 3. 테스트 코드 주의 사항 (Gotchas)

> [!WARNING]
> **std::string 문자열 비교 시 링킹 오류 경고 (LNK2019)**
> Google Test는 C++ 컴파일러 표준(std::variant 등)이 다를 경우 `EXPECT_EQ(std::string, const char*)` 를 출력할 때 `PrintStringTo` 를 찾지 못하고 `error LNK2019` 오류를 뿜을 수 있습니다.
> 이를 피하기 위해 문자열을 비교할 때는 무조건 `.c_str()` 확장과 `EXPECT_STREQ` 조합을 사용할 것을 당부합니다.
>
> **(X)** `EXPECT_EQ(errorString, "failed");`
> **(O)** `EXPECT_STREQ(errorString.c_str(), "failed");`

> [!IMPORTANT]
> **비동기 로직 및 콜백 테스트 요령**
> 비동기 스레딩이나 타이머(Timer) 콜백을 테스트할 때는, GTest 블록 안에서 단순히 함수를 호출하고 빠져나가면 백그라운드 스레드가 돌기도 전에 테스트가 종료됩니다(Pass 처리됨). 따라서 반드시 `std::atomic<bool>` 변수와 `std::this_thread::sleep_for()` 대기 상태를 구현하여 비동기 응답 값이 제대로 꽂혔는지 대기하고 검증해야 합니다.
>
> ```cpp
> TEST(TimerTest, OneShotFires) {
>     std::atomic<bool> fired{false};
>     Timer timer;
>     timer.Init();
>     timer.ScheduleOnce([&]() { fired = true; }, 100);
>     std::this_thread::sleep_for(std::chrono::milliseconds(500));
>     EXPECT_TRUE(fired.load());
> }
> ```

> [!CAUTION]
> **CRT 런타임 일치 필수 (`/MD`)**
> CoreKit과 GTest는 모두 `/MD` (MultiThreaded DLL) CRT로 빌드됩니다.
> 타 라이브러리와 CoreKit을 묶을 시 CRT가 다를 경우 (`/MT` vs `/MD`) 런타임 심볼 충돌이나 `__imp__` 함수 유실이 발생할 수 있습니다.
> `Verification/CMakeLists.txt`의 `gtest_force_shared_crt=ON` 설정이 해제되지 않도록 주의하세요.

---

## 4. 네트워크 의존 테스트 격리

실제 네트워크 접속(외부 서버, NTP 등)이 필요한 테스트는 CI 환경에서 실패할 수 있습니다.

```cpp
// 네트워크 의존 테스트는 환경 변수로 스킵 제어
TEST(NTPTest, LiveSync) {
    if (std::getenv("CI_SKIP_NETWORK")) GTEST_SKIP();
    // ...
}
```

실행 시 필터로 제외:

```powershell
.\CoreKitVerification.exe --gtest_filter=-NTPTest.*:FTPTest.*
```

---

## 5. C-ABI Python 테스트

Python 3가 설치되어 있고 `-DCOREKIT_EXPORT_C_ABI=ON` 빌드 시, POST_BUILD 훅으로 `test_corekit_c_api.py`가 자동 실행됩니다.

수동 실행:

```powershell
python test_corekit_c_api.py ..\Output\windows\DEBUG\bin\CoreKitC_D.dll
python test_corekit_c_api.py ..\Output\windows\RELEASE\bin\CoreKitC.dll
```

검증 항목 (31개):
- Logger 생성·콜백·드롭 카운트·파괴
- SysInfo (OS, CPU, RAM)
- ProcessInfo (PID, 메모리)
- MemoryMonitor (Working Set, Page Fault)
- MemoryPool (Acquire·Release)
- SlabPool (4개 버킷 크기)
- NetStat (TCP 연결 목록)
- TimeUtil (포맷 문자열, EpochMs, MonotonicMs)
- ThreadPool (Post·ThreadCount)
- Timer (ScheduleOnce·콜백 확인)
