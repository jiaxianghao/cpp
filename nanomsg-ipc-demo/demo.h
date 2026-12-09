#pragma once

#include "demo_wan.pb.h"

#include <nn.h>
#include <reqrep.h>

#include <iostream>
#include <string>

constexpr char endpoint[] = "ipc:///tmp/nanomsg-wan-demo.sock";

inline int fail(const char *operation)
{
    std::cerr << operation << ": " << nn_strerror(nn_errno()) << '\n';
    return 1;
}

constexpr char route[] = "wan";  // sizeof(route) includes the NUL separator.

inline bool send_frame(int socket, const google::protobuf::MessageLite &message)
{
    std::string frame(route, sizeof(route));
    if (!message.AppendToString(&frame))
    {
        std::cerr << "Could not serialize protobuf message\n";
        return false;
    }
    if (nn_send(socket, frame.data(), frame.size(), 0) < 0)
    {
        fail("nn_send");
        return false;
    }
    return true;
}

inline bool receive_frame(int socket, std::string &frame)
{
    char *data = nullptr;
    const int size = nn_recv(socket, &data, NN_MSG, 0);
    if (size < 0)
    {
        fail("nn_recv");
        return false;
    }
    frame.assign(data, size);
    nn_freemsg(data);
    return true;
}

inline bool parse_frame(const std::string &frame, google::protobuf::MessageLite &message)
{
    return frame.compare(0, sizeof(route), route, sizeof(route)) == 0 &&
           message.ParseFromArray(frame.data() + sizeof(route), frame.size() - sizeof(route));
}
