#pragma once
#include "../CoreKitTypes.h"
#include "ToastNotification.h"
#include "TrayIcon.h"
#include <string>

namespace CoreKit
{
    /**
     * @brief 알림 기능 통합 관리 모듈.
     *
     * CoreKit::Instance().Init({"NotificationManager"}) 로 활성화.
     * 내부에서 TrayIcon을 소유하며 토스트 알림과 트레이를 조율합니다.
     *
     * 사용 예:
     * @code
     *   auto* nm = CoreKit::Instance().Get<NotificationManager>();
     *
     *   // 간단 알림
     *   nm->Notify("제목", "내용");
     *
     *   // 상세 알림 (빌더)
     *   nm->Build()
     *      .SetTitle("경고")
     *      .SetBody("디스크 용량 부족")
     *      .SetPriority(NotificationPriority::High)
     *      .OnActivated([](const std::string&) { })
     *      .Show();
     *
     *   // 트레이 아이콘 설정
     *   nm->GetTrayIcon()->SetIcon("app.ico");
     *   nm->GetTrayIcon()->SetTooltip("MyApp 실행 중");
     *   nm->GetTrayIcon()->SetMenu({
     *       { "open",  "열기" },
     *       { "",      "",    true },
     *       { "quit",  "종료" },
     *   });
     * @endcode
     */
    class COREKIT_API NotificationManager : public IModule
    {
    public:
        NotificationManager();
        ~NotificationManager();

        Result<void> Init()     override;
        void         Shutdown() override;

        // ── 빠른 알림 API ────────────────────────────────────────────────
        void Notify(const std::string& title,
                    const std::string& body,
                    NotificationPriority priority = NotificationPriority::Normal);

        // ── 빌더 API ─────────────────────────────────────────────────────
        ToastNotification Build();

        // ── 트레이 아이콘 접근 ───────────────────────────────────────────
        TrayIcon* GetTrayIcon();

    private:
        friend class ToastNotification;

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
