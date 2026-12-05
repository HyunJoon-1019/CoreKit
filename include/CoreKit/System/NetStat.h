#pragma once

#include "CoreKit/CoreKitTypes.h"
#include <string>
#include <vector>
#include <memory>

namespace CoreKit
{
    enum class NetProtocol
    {
        TCP,
        UDP
    };

    enum class NetState
    {
        Unknown,
        Closed,
        Listen,
        SynSent,
        SynReceived,
        Established,
        FinWait1,
        FinWait2,
        CloseWait,
        Closing,
        LastAck,
        TimeWait,
        DeleteTCB
    };

    struct COREKIT_API NetConnection
    {
        NetProtocol protocol;
        std::string localIP;
        uint32_t    localPort;
        std::string remoteIP;
        uint32_t    remotePort;
        NetState    state;
        uint32_t    owningPid; // 0 if process lookup fails or lacks permission
    };

    class COREKIT_API NetStat : public IModule
    {
    public:
        NetStat();
        virtual ~NetStat();

        virtual Result<void> Init() override;
        virtual void         Shutdown() override;

        // Retrieves a list of active TCP and UDP connections with their states and owning PIDs.
        Result<std::vector<NetConnection>> GetConnections() const;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl; // Pimpl idiom for platform separation
    };
}
