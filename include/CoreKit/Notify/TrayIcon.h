#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <vector>
#include <functional>

namespace CoreKit
{
    /**
     * @brief 시스템 트레이 아이콘 관리.
     *
     * Windows: Shell_NotifyIcon (NOTIFYICONDATA) 기반.
     *          별도 메시지 스레드에서 숨김 윈도우를 통해 처리.
     * Linux/macOS: stub (추후 libappindicator / NSStatusBar 구현 예정).
     */
    class COREKIT_API TrayIcon : public IModule
    {
    public:
        TrayIcon();
        ~TrayIcon();

        Result<void> Init()     override;
        void         Shutdown() override;

        // ── 아이콘/툴팁 ─────────────────────────────────────────────────
        /**
         * @param iconPath  .ico 파일 경로. 빈 문자열이면 기본 애플리케이션 아이콘 사용.
         */
        void SetIcon   (const std::string& iconPath);
        void SetTooltip(const std::string& tooltip);

        // ── 우클릭 메뉴 ─────────────────────────────────────────────────
        void SetMenu       (const std::vector<TrayMenuItem>& items);
        void SetOnClick    (TrayClickCallback   cb);    // 좌클릭 (단일)
        void SetOnDblClick (TrayClickCallback   cb);    // 더블클릭
        void SetOnMenuClick(TrayMenuCallback    cb);    // 메뉴 항목 클릭

        // ── 말풍선 알림 (내부 전용, ToastNotification에서 호출) ─────────
        void ShowBalloon(const std::string& title,
                         const std::string& body,
                         NotificationPriority priority,
                         uint32_t durationMs);

        bool IsVisible() const;

    private:
        void MessageLoop();

        friend struct TrayIconWndProc; // Windows 메시지 콜백에서 Impl 접근 허용
        struct Impl;
        std::unique_ptr<Impl> m_impl;
        bool m_enabled { false };
    };
}
