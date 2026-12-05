#pragma once
#include "../CoreKitTypes.h"
#include <string>
#include <vector>
#include <functional>

namespace CoreKit
{
    /**
     * @brief 단일 Toast 알림 빌더.
     *
     * NotificationManager::Build()로 생성하고, 체이닝 후 Show()를 호출합니다.
     * Windows: Shell_NotifyIcon 말풍선(Balloon Tip) 기반 구현.
     * Linux  : libnotify 기반 (stub).
     * macOS  : NSUserNotification 기반 (stub).
     */
    class COREKIT_API ToastNotification
    {
    public:
        ToastNotification();
        ~ToastNotification();

        ToastNotification& SetTitle   (const std::string& title);
        ToastNotification& SetBody    (const std::string& body);
        ToastNotification& SetAppName (const std::string& appName);
        ToastNotification& SetPriority(NotificationPriority priority);
        ToastNotification& SetDuration(uint32_t durationMs);          // 표시 지속 시간 (기본 5000ms)
        ToastNotification& AddAction  (const NotificationAction& action);
        ToastNotification& OnActivated(ToastActivatedCallback cb);
        ToastNotification& OnDismissed(ToastDismissedCallback cb);

        /**
         * @brief 알림을 즉시 표시합니다.
         * @note  Show()는 내부적으로 TrayIcon의 숨김 윈도우를 통해 전송합니다.
         *        NotificationManager가 초기화되지 않은 경우 실패합니다.
         */
        Result<void> Show();

    private:
        friend class NotificationManager;

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
