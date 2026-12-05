#pragma once
#include <cstdint>
#include <cstddef>

namespace CoreKit
{
    // ── 네트워크 공통 상수 (L5: 중복 정의 제거) ─────────────────────────────
    /// IPC/TCP 전 모듈에서 공유하는 단일 상수 정의.
    /// 각 모듈의 로컬 정의는 이 헤더를 include 후 제거할 것.

    /// 단일 메시지의 최대 페이로드 크기 (64 MiB).
    /// 이 크기를 초과하는 메시지는 DoS 방어를 위해 거부됩니다.
    static constexpr uint32_t NETWORK_MAX_PAYLOAD = 64u * 1024u * 1024u;

    /// 수신 버퍼 기본 크기 (64 KiB).
    static constexpr size_t   NETWORK_RECV_BUFFER_SIZE = 65536;

    /// 프레임 헤더 크기 (4바이트 length-prefix).
    static constexpr size_t   NETWORK_FRAME_HEADER = 4;
}
