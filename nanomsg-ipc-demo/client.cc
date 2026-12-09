#include "demo.h"

int main()
{
    const int socket = nn_socket(AF_SP, NN_REQ);
    if (socket < 0)
    {
        return fail("nn_socket");
    }

    const int timeout_ms = 3000;
    if (nn_setsockopt(socket, NN_SOL_SOCKET, NN_SNDTIMEO, &timeout_ms, sizeof(timeout_ms)) < 0 ||
        nn_setsockopt(socket, NN_SOL_SOCKET, NN_RCVTIMEO, &timeout_ms, sizeof(timeout_ms)) < 0)
    {
        return fail("nn_setsockopt");
    }
    if (nn_connect(socket, endpoint) < 0)
    {
        return fail("nn_connect");
    }
    demo::wan::WanRequest request;
    request.mutable_get_status();
    std::string frame;
    demo::wan::WanResponse response;
    if (!send_frame(socket, request) || !receive_frame(socket, frame))
    {
        return 1;
    }
    nn_close(socket);
    if (!parse_frame(frame, response) || !response.has_result())
    {
        std::cerr << "Invalid WAN response\n";
        return 1;
    }
    std::cout << "result.code=" << response.result().code() << '\n';
    if (response.result().code() != 0 || !response.has_get_status() ||
        !response.get_status().has_snapshot())
    {
        return 1;
    }
    const auto &snapshot = response.get_status().snapshot();
    std::cout << "timestamp_ms=" << snapshot.timestamp_ms()
              << " operator_name=" << snapshot.signal().operator_name()
              << " rat=" << snapshot.signal().rat() << '\n';
    return 0;
}
