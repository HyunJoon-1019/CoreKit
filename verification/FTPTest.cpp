#include <gtest/gtest.h>
#include "CoreKit/Network/FTPClient.h"
#include "CoreKit/Network/SFTPClient.h"

using namespace CoreKit;

TEST(FTPTest, DISABLED_ConnectInvalidHost) {
    FTPClient ftp;
    ASSERT_TRUE(ftp.Init().IsOK());

    // Connection should fail gracefully returning Error since the domain doesn't exist
    auto res = ftp.Connect("invalid.host.never.exists.corekit.test", 21, "user", "pass");
    EXPECT_FALSE(res.IsOK());

    ftp.Shutdown();
}

TEST(SFTPTest, DISABLED_ConnectInvalidHost) {
    SFTPClient sftp;
    ASSERT_TRUE(sftp.Init().IsOK());

    auto res = sftp.ConnectWithKey("invalid.host.never.exists.corekit.test", 22, "user", "priv", "");
    // LibSSH2 might fail to resolve the host and thus return error cleanly without aborting.
    EXPECT_FALSE(res.IsOK());

    sftp.Shutdown();
}
