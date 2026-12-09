#include "demo.h"

#include <chrono>

int main()
{
    const int socket = nn_socket(AF_SP, NN_REP);
    if (socket < 0)
    {
        return fail("nn_socket");
    }
    if (nn_bind(socket, endpoint) < 0)
    {
        return fail("nn_bind");
    }

    std::cout << "listening: " << endpoint << std::endl;
    std::string frame;
    while (receive_frame(socket, frame))
    {
        demo::wan::WanRequest request;
        demo::wan::WanResponse response;
        if (parse_frame(frame, request) && request.has_get_status())
        {
            const auto now = std::chrono::system_clock::now().time_since_epoch();
            auto *snapshot = response.mutable_get_status()->mutable_snapshot();
            snapshot->set_timestamp_ms(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
            snapshot->mutable_signal()->set_operator_name("DemoCarrier");
            snapshot->mutable_signal()->set_rat("LTE");
            response.mutable_result()->set_code(0);
        }
        else
        {
            response.mutable_result()->set_code(-1);
        }
        if (!send_frame(socket, response))
        {
            break;
        }
    }
    nn_close(socket);
    return 1;
}
