// Two processes with the actual TCP protocol and the existing focused test's
// utility implementations. Never run its normal one-process game-port test.
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdlib.h>
#include <unistd.h>
#define main SingleProcessTCPTest
#include "../../tools/tcp_test/tcp_test.cpp"
#undef main
#include "TCP Protocol.cpp"

#define VERIFY(expr) do { CHECK(expr); if (sFailures) return Finish(); } while (0)

static int RealPort(PlatSocket socket)
{
    sockaddr_in local = {};
    socklen_t size = sizeof(local);
    if (getsockname((int)socket, reinterpret_cast<sockaddr*>(&local), &size) ||
        local.sin_addr.s_addr != htonl(INADDR_LOOPBACK))
        return -1;
    return ntohs(local.sin_port);
}

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    if (!strcmp(argv[1], "invalid")) {
        VERIFY(!PlatSocketTestLoopback() && !PlatSocketStartup());
        VERIFY(PlatSocketOpen(PLAT_SOCKET_DGRAM) == PLAT_SOCKET_INVALID);
        VERIFY(PlatSocketOpen(PLAT_SOCKET_STREAM) == PLAT_SOCKET_INVALID);
        return Finish();
    }
    if (!strcmp(argv[1], "normal")) {
        VERIFY(!PlatSocketTestLoopback() && PlatSocketStartup());
        return Finish();
    }
    VERIFY(PlatSocketTestLoopback());
    if (!strcmp(argv[1], "boundary")) return Finish();
    const bool host = !strcmp(argv[1], "host");
    VERIFY(host || !strcmp(argv[1], "client"));
    const int base = atoi(getenv("EE_TEST_MP_PORT")) + (host ? 0 : 16);
    const uint32_t loop = PlatSocketParseIPv4("127.0.0.1");
    VERIFY(PlatSocketGetRoutedAddress() == loop);
    uint32_t ip;
    VERIFY(PlatSocketResolveIPv4("localhost", &ip, 1) == 1 && ip == loop);
    VERIFY(!PlatSocketResolveIPv4("unavailable.invalid", &ip, 1));
    char name[32];
    VERIFY(!PlatSocketReverseLookup(PlatSocketParseIPv4("192.0.2.1"), name, sizeof(name)));
    PlatNetAdapter adapter;
    VERIFY(PlatSocketGetAdapters(&adapter, 1) == 1 && adapter.mAddress == loop);
    PlatSocket lobby = PlatSocketOpen(PLAT_SOCKET_DGRAM);
    VERIFY(lobby != PLAT_SOCKET_INVALID);
    PlatSockAddrIn endpoint = {};
    endpoint.mFamily = PLAT_AF_INET;
    endpoint.mPort = PlatHostToNet16(8585);
    VERIFY(PlatSocketBind(lobby, &endpoint) && PlatSocketSetBroadcast(lobby, 1));
    VERIFY(RealPort(lobby) == base + 7);
    int broadcast = -1;
    socklen_t size = sizeof(broadcast);
    VERIFY(!getsockopt((int)lobby, SOL_SOCKET, SO_BROADCAST, &broadcast, &size) && !broadcast);
    VERIFY(PlatSocketGetName(lobby, &endpoint) && endpoint.mAddress == loop && PlatNetToHost16(endpoint.mPort) == 8585);
    endpoint.mPort = PlatHostToNet16(7);
    VERIFY(PlatSocketSendTo(lobby, "x", 1, &endpoint) == -1 && PlatSocketLastError() == PLAT_SOCK_EACCES);
    VERIFY(!PlatSocketConnect(lobby, &endpoint));
    endpoint.mAddress = PlatSocketParseIPv4("127.0.0.2");
    endpoint.mPort = PlatHostToNet16(8888);
    VERIFY(!PlatSocketConnect(lobby, &endpoint) && PlatSocketLastError() == PLAT_SOCK_EACCES);
    // An unrelated sender on the same Mac must not enter the game's client list.
    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_len = sizeof(local);
    local.sin_addr.s_addr = loop;
    int other = socket(AF_INET, SOCK_DGRAM, 0);
    VERIFY(other >= 0 && !bind(other, reinterpret_cast<sockaddr*>(&local), sizeof(local)));
    local.sin_port = htons(base + 7);
    VERIFY(sendto(other, "x", 1, 0, reinterpret_cast<sockaddr*>(&local), sizeof(local)) == 1);
    VERIFY(!close(other));
    char unexpected;
    VERIFY(PlatSocketWait(lobby, PLAT_SOCKET_WAIT_READ, kTimeout) > 0);
    VERIFY(PlatSocketRecvFrom(lobby, &unexpected, 1, &endpoint) < 0 && PlatSocketLastError() == PLAT_SOCK_EWOULDBLOCK);
    VERIFY(NPIMActivate() == 0);
    VERIFY(strcmp(NPIMGetLocalAddress(0), "127.0.0.1") == 0);
    TSEvent *data, *xfer, *accept;
    VERIFY(TSScheduler::CreateEvent(data) == kErrorOK);
    VERIFY(TSScheduler::CreateEvent(xfer) == kErrorOK);
    VERIFY(TSScheduler::CreateEvent(accept) == kErrorOK);
    TCPServer* server = NULL;
    TCPConnection *client = NULL, *stream = NULL, *transfer = NULL;
    unsigned long count = 0, index = 99;
    char buf[1024] = {};
    const UWideString game("Test");
    if (host) {
        VERIFY(NPIMPublish("EEService", game, {1, 1}, data, xfer, accept, &server, false, true, 0) == kOK);
        VERIFY(PlatNetToHost16(server->mPort) == 33334);
        VERIFY(RealPort(server->mSocket) == base && RealPort(server->mXferSocket) == base);
        VERIFY(RealPort(gSocket7280) == base + 1);
        int stranger = socket(AF_INET, SOCK_STREAM, 0);
        local.sin_port = htons(base);
        VERIFY(stranger >= 0 && !connect(stranger, reinterpret_cast<sockaddr*>(&local), sizeof(local)));
        VERIFY(PlatSocketWait(server->mSocket, PLAT_SOCKET_WAIT_READ, kTimeout) > 0);
        VERIFY(PlatSocketAccept(server->mSocket, NULL) == PLAT_SOCKET_INVALID && PlatSocketLastError() == PLAT_SOCK_EACCES);
        VERIFY(!close(stranger));
        puts("ready");
        fflush(stdout);
    } else {
        endpoint.mPort = PlatHostToNet16(8585);
        endpoint.mAddress = PLAT_INADDR_BROADCAST;
        VERIFY(PlatSocketSendTo(lobby, "query", 5, &endpoint) == 5);
    }
    VERIFY(PlatSocketWait(lobby, PLAT_SOCKET_WAIT_READ, kTimeout) > 0);
    VERIFY(PlatSocketRecvFrom(lobby, buf, sizeof(buf), &endpoint) == 5);
    VERIFY(endpoint.mAddress == loop && PlatNetToHost16(endpoint.mPort) == 8585);
    VERIFY(!memcmp(buf, host ? "query" : "reply", 5));
    if (host) {
        VERIFY(PlatSocketSendTo(lobby, "reply", 5, &endpoint) == 5);
        VERIFY(ReceiveWithin(data, [&] { return NPIMReceiveFrom(&server, sizeof(buf), buf, &count, &index); }) == kOK);
        VERIFY(index == 0 && count == 5 && !memcmp(buf + 1, "\x22" "abc", 4));
        VERIFY(server->mClients.size() == 1 && server->mClients[0]->mAddress == loop);
        VERIFY(PlatNetToHost16(server->mClients[0]->mPort) == base + 16 + 8);
        char reply[] = "_pong";
        VERIFY(NPIMSendTo(&server, 0, reply, 5) == kOK);
        VERIFY(ReceiveWithin(data, [&] { return NPIMAccept(&server, &stream); }) == kOK);
        VERIFY(ReceiveWithin(accept, [&] { return NPIMAcceptForXfer(&server, &transfer); }) == kOK);
        VERIFY(server->mConnections[0] == transfer);
        char file[] = "payload";
        VERIFY(NPIMXferSendTo(&server, 0, file, 7) == kOK);
        // Service discovery while waiting for a second message from the same client.
        VERIFY(ReceiveWithin(data, [&] { return NPIMReceiveFrom(&server, sizeof(buf), buf, &count, &index); }) == kOK);
        VERIFY(index == 0 && count == 5 && !memcmp(buf + 1, "done", 4));
    } else {
        VERIFY(NPIMConnect("127.0.0.1", "EEService", game, 2, data, &client, 0) == kOK);
        VERIFY(RealPort(client->mSocket) == base + 8);
        char join[] = "_\x22" "abc";
        VERIFY(NPIMSend(&client, join, 5) == kOK);
        VERIFY(ReceiveWithin(data, [&] { return NPIMReceive(&client, sizeof(buf), buf, &count); }) == kOK);
        VERIFY(count == 5 && !memcmp(buf + 1, "pong", 4));
        VERIFY(NPIMConnect("127.0.0.1", "EEService", game, 1, data, &stream, 0) == kOK);
        TCPHost* remote = reinterpret_cast<TCPHost*>(client);
        VERIFY(NPIMConnectForXfer(&remote, 1, xfer, &transfer) == kOK);
        VERIFY(ReceiveWithin(xfer, [&] { return NPIMXferReceive(sizeof(buf), buf, &count); }) == kOK);
        VERIFY(count == 7 && !memcmp(buf, "payload", 7));
        VERIFY(QueryGames("EEService", NULL) == kOK && NPIMGetDetectedGameCount() == 1);
        VERIFY(gDetectedGames[0].mAddress == game && gDetectedGames[0].mDatagramAddress.mAddress == loop);
        char done[] = "_done";
        VERIFY(NPIMSend(&client, done, 5) == kOK);
    }
    VERIFY(PlatSocketClose(lobby));
    VERIFY(PlatSocketClose(stream->mSocket));
    delete stream;
    VERIFY(PlatSocketClose(transfer->mSocket));
    if (host) {
        VERIFY(NPIMCloseServer(&server) == kOK); // server owns transfer
    } else {
        delete transfer;
        VERIFY(PlatSocketClose(client->mSocket));
        delete client;
    }
    TSScheduler::DestroyEvent(data);
    TSScheduler::DestroyEvent(accept);
    TSScheduler::DestroyEvent(xfer);
    VERIFY(NPIMDeactivate() == kOK);
    return Finish();
}
